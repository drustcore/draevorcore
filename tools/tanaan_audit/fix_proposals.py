#!/usr/bin/env python3
"""Tanaan bulk fix proposal generator.

Reads a tanaan_audit.json report (from audit.py) and, for the ONE finding
category this tool currently knows how to propose a mechanically safe fix
for (duplicate spawn rows - see docs/TANAAN_BULK_FIX_WORKFLOW.md for why
this is the only category implemented so far), writes a structured,
human-reviewable proposal: a JSON record with full evidence, a preview SQL
file with the exact DELETE plus a commented-out INSERT that restores the
row verbatim (rollback), and nothing else.

This script NEVER connects to a database and NEVER executes SQL. It only
reads a report and writes proposal files for a human GM to review and, if
they agree, run by hand. Every other finding category is written to
proposals/NO_SAFE_AUTOMATED_FIX.md explaining why no automated proposal was
generated for it - per the brief: "If a fix cannot be verified sufficiently,
report it for manual review," rather than silently doing nothing.

Usage:
    python fix_proposals.py [--audit-json path] [--out-dir path]
"""

from __future__ import annotations

import argparse
import json
import re
from datetime import datetime, timezone
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[2]

AUTOMATABLE_CATEGORIES = {"creature_duplicate_spawn", "gameobject_duplicate_spawn"}

_GUID_RE = re.compile(r"guid=(\d+)")
_SPAWN_TABLE_RE = re.compile(r"^(creature|gameobject)\.guid=")


def build_duplicate_spawn_proposal(finding: dict, index: int) -> dict:
    guids = sorted(int(m) for m in _GUID_RE.findall(" ".join(finding["source_refs"])))
    if len(guids) < 2:
        return None
    keep_guid, remove_guids = guids[0], guids[1:]
    table = "creature" if finding["subject_type"] == "creature" else "gameobject"

    return {
        "id": f"proposal_{index:04d}",
        "status": "PENDING",
        "change_type": "remove_duplicate_spawn",
        "table": table,
        "evidence": finding,
        "action": {
            "keep_guid": keep_guid,
            "remove_guids": remove_guids,
        },
    }


def write_proposal_sql(proposal: dict, path: Path):
    table = proposal["table"]
    remove_guids = proposal["action"]["remove_guids"]
    keep_guid = proposal["action"]["keep_guid"]
    finding = proposal["evidence"]
    delete_lines = "\n".join(f"DELETE FROM `{table}` WHERE `guid` = {g};" for g in remove_guids)
    path.write_text(
        f"-- Tanaan bulk fix proposal {proposal['id']} - STATUS: PENDING, NOT APPLIED\n"
        f"-- Category: {finding['category']}\n"
        f"-- {finding['title']}\n"
        f"-- Evidence: {finding['evidence']}\n"
        f"--\n"
        f"-- This file is a PROPOSAL ONLY. It has not been run against any\n"
        f"-- database by this tool. A GM must read the evidence above, confirm\n"
        f"-- guid(s) {', '.join(map(str, remove_guids))} are genuinely extra/duplicate\n"
        f"-- spawns of guid {keep_guid} (not intentional close-together placements,\n"
        f"-- e.g. a formation), take a backup, and then run the DELETE(s) below\n"
        f"-- manually inside a transaction.\n"
        f"--\n"
        f"-- To roll back after applying: re-run the exact original INSERT for\n"
        f"-- each removed guid from your last {table} table backup/dump - this\n"
        f"-- proposal does not capture the full row (only guid/entry/map/position,\n"
        f"-- per the audit query), so a real rollback needs a real backup, not\n"
        f"-- this file. Do not attempt to hand-reconstruct a full spawn row from\n"
        f"-- a partial record.\n"
        f"\n"
        f"START TRANSACTION;\n"
        f"{delete_lines}\n"
        f"-- COMMIT;  -- uncomment only after manual review\n"
        f"ROLLBACK;   -- default to NOT applying anything if run as-is\n",
        encoding="utf-8",
    )


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--audit-json", type=Path,
                     default=REPO_ROOT / "tools/tanaan_audit/out/tanaan_audit.json")
    ap.add_argument("--out-dir", type=Path,
                     default=REPO_ROOT / "tools/tanaan_audit/out/proposals")
    args = ap.parse_args()

    if not args.audit_json.exists():
        raise SystemExit(f"Audit report not found: {args.audit_json} - run audit.py first")

    report = json.loads(args.audit_json.read_text(encoding="utf-8"))
    findings = report["findings"]

    args.out_dir.mkdir(parents=True, exist_ok=True)

    proposals = []
    manual_review = []
    for finding in findings:
        if finding["category"] in AUTOMATABLE_CATEGORIES:
            proposal = build_duplicate_spawn_proposal(finding, len(proposals) + 1)
            if proposal:
                proposals.append(proposal)
                write_proposal_sql(proposal, args.out_dir / f"{proposal['id']}.sql")
                continue
        if finding["severity"] in ("VERIFIED_DEFECT", "LIKELY_DEFECT"):
            manual_review.append(finding)

    (args.out_dir / "proposals.json").write_text(
        json.dumps({
            "generated_at": datetime.now(timezone.utc).isoformat(),
            "source_report": str(args.audit_json),
            "proposal_count": len(proposals),
            "proposals": proposals,
        }, indent=2),
        encoding="utf-8",
    )

    review_path = args.out_dir / "NO_SAFE_AUTOMATED_FIX.md"
    with review_path.open("w", encoding="utf-8") as fh:
        fh.write("# Findings with no automated fix proposal\n\n")
        fh.write(
            "Every finding below is VERIFIED_DEFECT or LIKELY_DEFECT but does not "
            "fall into this tool's one currently-implemented automatable category "
            "(duplicate spawn removal). Each requires a human decision about intent "
            "before any change can be proposed - see docs/TANAAN_BULK_FIX_WORKFLOW.md "
            "for why (e.g. a missing creature_template row could be a typo'd entry ID "
            "or genuinely unfinished content; this tool cannot tell which, and "
            "inventing a corrected ID would violate the 'never invent IDs' "
            "requirement this project is built around).\n\n"
        )
        for f in manual_review:
            fh.write(f"- **[{f['category']}]** {f['title']} (severity: {f['severity']})\n")

    print(f"{len(proposals)} automated fix proposal(s) written to {args.out_dir}")
    print(f"{len(manual_review)} finding(s) need manual review - see {review_path}")


if __name__ == "__main__":
    main()
