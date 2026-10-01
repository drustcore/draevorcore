#!/usr/bin/env python3
"""Tanaan Jungle Intro bulk quest/NPC/GameObject auditor.

Read-only, offline, operator-triggered. Never writes to any database and
never runs inside the worldserver process - see docs/TANAAN_BULK_QUEST_AUDIT_PLAN.md
for the design rationale and docs/TANAAN_TESTING.md for what this tool
does and does not prove.

The ID universe this tool checks is parsed directly from
src/server/scripts/Draenor/TanaanIntro/tanaan_jungle.h at run time (not
duplicated here), so it can never drift out of sync with the actual game
source. Every SQL statement issued is a SELECT; this is enforced in code
(WorldDB.query asserts on the first keyword) as well as by convention.

Usage:
    python audit.py                          # full audit, JSON + Markdown to ./out
    python audit.py --quest-id 34420          # filter to one quest
    python audit.py --category quest_chain    # filter to one check category
    python audit.py --faction horde           # filter faction-tagged findings
"""

from __future__ import annotations

import argparse
import csv
import io
import json
import re
import shutil
import subprocess
import sys
from dataclasses import dataclass, field, asdict
from datetime import datetime, timezone
from pathlib import Path
from typing import Optional

REPO_ROOT = Path(__file__).resolve().parents[2]
TANAAN_H = REPO_ROOT / "src/server/scripts/Draenor/TanaanIntro/tanaan_jungle.h"
TANAAN_CPP = REPO_ROOT / "src/server/scripts/Draenor/TanaanIntro/tanaan_jungle.cpp"
WORLDSERVER_CONF = REPO_ROOT / "worldserver.conf"
WORLDSERVER_CONF_DIST = REPO_ROOT / "src/server/worldserver/worldserver.conf.dist"

SEVERITY_VERIFIED = "VERIFIED_DEFECT"
SEVERITY_LIKELY = "LIKELY_DEFECT"
SEVERITY_UNRESOLVED = "UNRESOLVED"
SEVERITY_NONE = "NO_ISSUE_FOUND"


# --------------------------------------------------------------------------
# Findings
# --------------------------------------------------------------------------

@dataclass
class Finding:
    category: str              # e.g. "quest_exists", "quest_chain", "npc_scriptname", "phase_overlap"
    severity: str               # one of the SEVERITY_* constants above
    subject_type: str           # "quest" | "creature" | "gameobject" | "phase_bit"
    subject_id: str             # quest/entry id, or symbolic name for phase bits
    faction: str                # "horde" | "alliance" | "both" | "n/a"
    title: str
    evidence: str
    source_refs: list = field(default_factory=list)   # file:line or table.column citations


# --------------------------------------------------------------------------
# Parsing the Tanaan ID universe straight from the game source
# --------------------------------------------------------------------------

_ENUM_BLOCK_RE = re.compile(
    r"namespace\s+(\w+)\s*\{\s*enum\s*\{(.*?)\}\s*;\s*\}", re.DOTALL
)
_ENUM_ENTRY_RE = re.compile(r"(\w+)\s*=\s*(0x[0-9A-Fa-f]+|-?\d+)")


def _strip_comments(text: str) -> str:
    text = re.sub(r"/\*.*?\*/", " ", text, flags=re.DOTALL)
    text = re.sub(r"//.*", "", text)
    return text


def parse_enum_namespaces(cpp_header_text: str) -> dict:
    """Returns {namespace_name: {entry_name: int_value}} for every
    `namespace X { enum { ... }; }` block in the header - this is how
    tanaan_jungle.h is structured (verified by direct read)."""
    clean = _strip_comments(cpp_header_text)
    result = {}
    for ns_match in _ENUM_BLOCK_RE.finditer(clean):
        ns_name, body = ns_match.group(1), ns_match.group(2)
        entries = {}
        for entry_match in _ENUM_ENTRY_RE.finditer(body):
            name, raw_val = entry_match.groups()
            entries[name] = int(raw_val, 16) if raw_val.lower().startswith("0x") else int(raw_val)
        result[ns_name] = entries
    return result


def load_tanaan_ids():
    text = TANAAN_H.read_text(encoding="utf-8", errors="replace")
    namespaces = parse_enum_namespaces(text)
    return namespaces


_SCRIPTNAME_CTOR_RE = re.compile(
    r"class\s+(\w+)\s*:\s*public\s+(CreatureScript|GameObjectScript|PlayerScript)\b.*?"
    r"\1\s*\(\s*\)\s*:\s*(?:CreatureScript|GameObjectScript|PlayerScript)\s*\(\s*\"([^\"]+)\"\s*\)",
    re.DOTALL,
)


def load_registered_scriptnames(cpp_text: str) -> dict:
    """Returns {registered_name: (class_name, base_type)} for every
    CreatureScript/GameObjectScript/PlayerScript registered in
    tanaan_jungle.cpp, by scanning for the project's own established
    `class X : public YScript { public: X() : YScript("name") {...} };`
    pattern (confirmed convention - see AI_QUEST_ASSISTANT_RESEARCH.md
    section 2.3 for the same constructor-registers-itself pattern used
    project-wide)."""
    clean = _strip_comments(cpp_text)
    out = {}
    for m in _SCRIPTNAME_CTOR_RE.finditer(clean):
        class_name, base_type, script_name = m.groups()
        out[script_name] = (class_name, base_type)
    return out


_SUMMON_ENTRY_RE = re.compile(
    r"Summon(?:Creature|GameObject)\s*\(\s*(\d+)"
)


def load_summoned_entries(cpp_text: str) -> set:
    """Entries passed to SummonCreature/SummonGameObject anywhere in the
    file - used to avoid flagging 'zero static spawns' as a defect for
    entries that are only ever created dynamically at runtime."""
    clean = _strip_comments(cpp_text)
    return {int(m.group(1)) for m in _SUMMON_ENTRY_RE.finditer(clean)}


# --------------------------------------------------------------------------
# Read-only DB access (shells out to the mysql CLI client - no new Python
# dependency needed; every call is asserted SELECT-only)
# --------------------------------------------------------------------------

class WorldDB:
    def __init__(self, host: str, port: str, user: str, password: str, database: str, mysql_exe: str):
        self.host, self.port, self.user, self.password, self.database = host, port, user, password, database
        self.mysql_exe = mysql_exe
        self.query_count = 0

    @classmethod
    def from_worldserver_conf(cls, conf_path: Path, mysql_exe: str) -> "WorldDB":
        text = conf_path.read_text(encoding="utf-8", errors="replace")
        m = re.search(r'^\s*WorldDatabaseInfo\s*=\s*"([^"]+)"', text, re.MULTILINE)
        if not m:
            raise RuntimeError(f"WorldDatabaseInfo not found in {conf_path}")
        host, port, user, password, database = m.group(1).split(";")
        return cls(host, port, user, password, database, mysql_exe)

    def query(self, sql: str) -> list:
        first_word = sql.strip().split(None, 1)[0].upper()
        if first_word not in ("SELECT", "SHOW", "DESCRIBE", "DESC"):
            raise RuntimeError(f"Refusing non-read-only statement: {sql[:80]!r}")
        self.query_count += 1
        cmd = [
            self.mysql_exe,
            f"-h{self.host}", f"-P{self.port}", f"-u{self.user}", f"-p{self.password}",
            "-N", "-B", self.database, "-e", sql,
        ]
        result = subprocess.run(cmd, capture_output=True, text=True, timeout=30)
        if result.returncode != 0:
            raise RuntimeError(f"Query failed: {result.stderr.strip()}\nSQL: {sql}")
        rows = []
        for line in result.stdout.splitlines():
            if not line:
                continue
            rows.append(line.split("\t"))
        return rows

    def query_one_col(self, sql: str) -> list:
        return [row[0] for row in self.query(sql)]


def find_mysql_exe(explicit: Optional[str]) -> str:
    if explicit:
        return explicit
    found = shutil.which("mysql")
    if found:
        return found
    fallback = r"C:\Program Files\MySQL\MySQL Server 5.7\bin\mysql.exe"
    if Path(fallback).exists():
        return fallback
    raise RuntimeError("mysql client not found - pass --mysql-exe explicitly")


def esc(value) -> str:
    """Minimal SQL-safe literal for the integer/enum-derived IDs this tool
    ever interpolates - every value passed through this function originates
    from parsing tanaan_jungle.h's own enums (ints) or from a fixed
    allowlist of column/table names in this file, never from unsanitized
    CLI input used as SQL text."""
    return str(int(value))


# --------------------------------------------------------------------------
# Quest checks
# --------------------------------------------------------------------------

FACTION_SUFFIX_RE = re.compile(r"(Ally|Alliance|Horde)$")


def guess_faction_from_name(enum_name: str) -> str:
    m = FACTION_SUFFIX_RE.search(enum_name)
    if not m:
        return "both"
    return "alliance" if m.group(1) in ("Ally", "Alliance") else "horde"


def check_quests(db: WorldDB, quests: dict) -> list:
    findings = []
    ids = sorted(set(quests.values()))
    id_list = ",".join(esc(i) for i in ids)

    rows = db.query(
        f"SELECT Id, RequiredTeam, PrevQuestId, NextQuestId, Title "
        f"FROM quest_template WHERE Id IN ({id_list})"
    )
    by_id = {int(r[0]): r for r in rows}

    name_by_id = {}
    for name, qid in quests.items():
        name_by_id.setdefault(qid, name)

    for name, qid in sorted(quests.items(), key=lambda kv: kv[1]):
        faction = guess_faction_from_name(name)
        if qid not in by_id:
            findings.append(Finding(
                category="quest_exists", severity=SEVERITY_VERIFIED,
                subject_type="quest", subject_id=str(qid), faction=faction,
                title=f"{name} (quest {qid}) has no quest_template row",
                evidence="quest_template lookup returned 0 rows for this ID, but it is "
                         "referenced by tanaan_jungle.h/.cpp - any code path that reaches "
                         "sObjectMgr->GetQuestTemplate(qid) for this ID gets NULL. The "
                         "existing OnLogin handler already defends against exactly this "
                         "for QuestStartDraenor (tanaan_jungle.cpp ~line 1475-1485).",
                source_refs=[f"tanaan_jungle.h:{name}={qid}", "quest_template"],
            ))
            continue

        _, required_team, prev_id, next_id, title = by_id[qid]
        required_team = int(required_team)

        # Faction-naming vs RequiredTeam cross-check.
        if faction in ("horde", "alliance") and required_team == -1:
            findings.append(Finding(
                category="quest_faction_requirement", severity=SEVERITY_UNRESOLVED,
                subject_type="quest", subject_id=str(qid), faction=faction,
                title=f"{name} (quest {qid}, '{title}') is named as {faction}-only but "
                      f"quest_template.RequiredTeam = -1 (no restriction)",
                evidence="This does not by itself mean the quest is reachable by the wrong "
                         "faction - availability may instead be correctly enforced by "
                         "phase-gating the NPC that offers it (verified elsewhere in this "
                         "fork to gate interaction, see docs/TANAAN_ISOLATION_RESEARCH.md "
                         "section 2), or by a code-side GetTeamId() check before an "
                         "AddQuest() call. Distinguishing those requires tracing this "
                         "specific quest's grant path in tanaan_jungle.cpp, which this "
                         "automated pass does not do per-quest - flagged for manual review, "
                         "not asserted as broken.",
                source_refs=[f"quest_template.RequiredTeam (Id={qid})", f"tanaan_jungle.h:{name}"],
            ))
        elif faction in ("horde", "alliance"):
            findings.append(Finding(
                category="quest_faction_requirement", severity=SEVERITY_NONE,
                subject_type="quest", subject_id=str(qid), faction=faction,
                title=f"{name} (quest {qid}) RequiredTeam is set ({required_team})",
                evidence="quest_template.RequiredTeam is non-default; consistent with the "
                         "faction implied by this quest's own name.",
                source_refs=[f"quest_template.RequiredTeam (Id={qid})"],
            ))

        # Chain reference integrity - only for links that point at another
        # Tanaan quest (a link to a quest outside this chain is out of scope
        # for this tool and not flagged).
        for link_name, link_id in (("PrevQuestId", int(prev_id)), ("NextQuestId", int(next_id))):
            if link_id == 0:
                continue
            if link_id in name_by_id and link_id not in by_id:
                findings.append(Finding(
                    category="quest_chain", severity=SEVERITY_VERIFIED,
                    subject_type="quest", subject_id=str(qid), faction=faction,
                    title=f"{name} (quest {qid}).{link_name}={link_id} points at a Tanaan "
                          f"quest ID with no quest_template row",
                    evidence=f"{link_id} matches {name_by_id.get(link_id, '?')} in "
                             f"tanaan_jungle.h but has no quest_template row (see the "
                             f"quest_exists finding for that ID).",
                    source_refs=[f"quest_template.{link_name} (Id={qid})"],
                ))

        # Objectives.
        obj_rows = db.query(
            f"SELECT ID, Type, ObjectID, Amount FROM quest_template_objective WHERE QuestID = {esc(qid)}"
        )
        if not obj_rows:
            findings.append(Finding(
                category="quest_objectives", severity=SEVERITY_LIKELY,
                subject_type="quest", subject_id=str(qid), faction=faction,
                title=f"{name} (quest {qid}, '{title}') has no quest_template_objective rows",
                evidence="A quest with zero objective rows may be intentional (e.g. a "
                         "pure reward/flag quest granted and immediately turned in by "
                         "code, as seen for QuestOnslaughtEnd at tanaan_jungle.cpp "
                         "~line 1427-1434) - flagged as likely rather than verified "
                         "since this was not cross-checked per-quest against its grant "
                         "path.",
                source_refs=["quest_template_objective"],
            ))
        else:
            # QUEST_OBJECTIVE_TYPE_NPC=0, ITEM=1, GO=2, NPC_INTERACT=3, CURRENCY=4, SPELL=5
            # (verified: AI_QUEST_ASSISTANT_RESEARCH.md section 2.3, QuestDef.h:198-216)
            for obj_id, obj_type, object_id, amount in obj_rows:
                obj_type = int(obj_type)
                object_id = int(object_id)
                if obj_type in (0, 3) and object_id > 0:  # NPC / NPC_INTERACT
                    exists = db.query_one_col(f"SELECT entry FROM creature_template WHERE entry = {esc(object_id)}")
                    if not exists:
                        findings.append(Finding(
                            category="quest_objective_target", severity=SEVERITY_VERIFIED,
                            subject_type="quest", subject_id=str(qid), faction=faction,
                            title=f"{name} (quest {qid}) objective {obj_id} targets creature "
                                  f"entry {object_id}, which has no creature_template row",
                            evidence="quest_template_objective.Type indicates an NPC-kill/"
                                     "interact objective whose ObjectID does not resolve.",
                            source_refs=[f"quest_template_objective.ID={obj_id}"],
                        ))
                elif obj_type == 2 and object_id > 0:  # GO
                    exists = db.query_one_col(f"SELECT entry FROM gameobject_template WHERE entry = {esc(object_id)}")
                    if not exists:
                        findings.append(Finding(
                            category="quest_objective_target", severity=SEVERITY_VERIFIED,
                            subject_type="quest", subject_id=str(qid), faction=faction,
                            title=f"{name} (quest {qid}) objective {obj_id} targets gameobject "
                                  f"entry {object_id}, which has no gameobject_template row",
                            evidence="quest_template_objective.Type indicates a GameObject "
                                     "objective whose ObjectID does not resolve.",
                            source_refs=[f"quest_template_objective.ID={obj_id}"],
                        ))

        # Starter/ender wiring (informational - the intro chain also grants
        # quests directly from code, so an absence here is not automatically
        # a defect; see quest_faction_requirement handling above for the
        # same caveat pattern).
        starters = db.query_one_col(f"SELECT id FROM creature_queststarter WHERE quest = {esc(qid)}") + \
                   db.query_one_col(f"SELECT id FROM gameobject_queststarter WHERE quest = {esc(qid)}")
        enders = db.query_one_col(f"SELECT id FROM creature_questender WHERE quest = {esc(qid)}") + \
                 db.query_one_col(f"SELECT id FROM gameobject_questender WHERE quest = {esc(qid)}")
        if not starters and not enders:
            findings.append(Finding(
                category="quest_starter_ender", severity=SEVERITY_UNRESOLVED,
                subject_type="quest", subject_id=str(qid), faction=faction,
                title=f"{name} (quest {qid}) has no creature/gameobject queststarter or "
                      f"questender row",
                evidence="Not necessarily broken - this intro chain grants some quests "
                         "directly via Player::AddQuest()/RewardQuest() in code rather "
                         "than a clickable NPC/GO (confirmed for at least "
                         "QuestOnslaughtEnd, QuestShadowOfTheWorldbreaker). Flagged for "
                         "manual confirmation this is one of those cases, not asserted "
                         "as a defect.",
                source_refs=["creature_queststarter", "creature_questender",
                             "gameobject_queststarter", "gameobject_questender"],
            ))
    return findings


# --------------------------------------------------------------------------
# Creature / GameObject checks
# --------------------------------------------------------------------------

def check_entities(db: WorldDB, entries: dict, table: str, spawn_table: str,
                    registered_names: dict, summoned: set, subject_type: str) -> list:
    findings = []
    ids = sorted(set(entries.values()))
    if not ids:
        return findings
    id_list = ",".join(esc(i) for i in ids)

    name_by_id = {}
    for name, eid in entries.items():
        name_by_id.setdefault(eid, name)

    rows = db.query(f"SELECT entry, ScriptName, faction FROM {table} WHERE entry IN ({id_list})")
    by_id = {int(r[0]): r for r in rows}

    for name, eid in sorted(entries.items(), key=lambda kv: kv[1]):
        if eid not in by_id:
            findings.append(Finding(
                category=f"{subject_type}_exists", severity=SEVERITY_VERIFIED,
                subject_type=subject_type, subject_id=str(eid), faction="n/a",
                title=f"{name} (entry {eid}) has no {table} row",
                evidence=f"{table} lookup returned 0 rows for this entry, but it is "
                         f"referenced in tanaan_jungle.h.",
                source_refs=[f"tanaan_jungle.h:{name}={eid}", table],
            ))
            continue

        _, script_name, faction_id = by_id[eid]

        if script_name and script_name not in registered_names:
            findings.append(Finding(
                category=f"{subject_type}_scriptname", severity=SEVERITY_LIKELY,
                subject_type=subject_type, subject_id=str(eid), faction="n/a",
                title=f"{name} (entry {eid}) has ScriptName='{script_name}' with no "
                      f"matching registered script found in tanaan_jungle.cpp",
                evidence="Searched tanaan_jungle.cpp for a "
                         "`class X : public CreatureScript/GameObjectScript { X() : "
                         "...Script(\"name\") ... }` registration matching this exact "
                         "string. Not found there - the script may legitimately live in "
                         "a different file (this tool only scans tanaan_jungle.cpp, per "
                         "its Tanaan-specific scope), so this is likely rather than "
                         "verified.",
                source_refs=[f"{table}.ScriptName (entry={eid})"],
            ))

        spawns = db.query_one_col(f"SELECT guid FROM {spawn_table} WHERE id = {esc(eid)}")
        if not spawns and eid not in summoned:
            findings.append(Finding(
                category=f"{subject_type}_spawn", severity=SEVERITY_LIKELY,
                subject_type=subject_type, subject_id=str(eid), faction="n/a",
                title=f"{name} (entry {eid}) has no {spawn_table} rows and is never "
                      f"passed to Summon{'Creature' if subject_type=='creature' else 'GameObject'}() "
                      f"in tanaan_jungle.cpp",
                evidence=f"No static spawn found in {spawn_table}, and this entry does "
                         f"not appear as a Summon...() argument anywhere in "
                         f"tanaan_jungle.cpp either - a designed content entity that can "
                         f"never actually appear in the world would look exactly like "
                         f"this. Could also be summoned from a different file (Custom "
                         f"scripts, SmartAI) not scanned by this tool - likely, not "
                         f"verified.",
                source_refs=[spawn_table, "tanaan_jungle.cpp (Summon* scan)"],
            ))
    return findings


DUPLICATE_DIST_THRESHOLD = 1.0  # world units - two spawns of the same entry+map closer than this are almost certainly a duplicate, not two intentional placements


def _cluster_by_proximity(spawns: list, threshold: float) -> list:
    """Union-find clustering of (guid, x, y, z) tuples so that a group of
    N mutually-close duplicates produces ONE cluster, not C(N,2) pairs."""
    parent = {s[0]: s[0] for s in spawns}

    def find(g):
        while parent[g] != g:
            parent[g] = parent[parent[g]]
            g = parent[g]
        return g

    def union(a, b):
        ra, rb = find(a), find(b)
        if ra != rb:
            parent[ra] = rb

    for i in range(len(spawns)):
        for j in range(i + 1, len(spawns)):
            g1, x1, y1, z1 = spawns[i]
            g2, x2, y2, z2 = spawns[j]
            dist = ((x1 - x2) ** 2 + (y1 - y2) ** 2 + (z1 - z2) ** 2) ** 0.5
            if dist <= threshold:
                union(g1, g2)

    clusters = {}
    by_guid = {s[0]: s for s in spawns}
    for guid in parent:
        clusters.setdefault(find(guid), []).append(by_guid[guid])
    return [c for c in clusters.values() if len(c) > 1]


def check_duplicate_spawns(db: WorldDB, entries: dict, spawn_table: str, subject_type: str) -> list:
    """Detects clusters of near-identical spawn rows for the same entry+map
    (same class of defect as the already-fixed Cost of War Khadgar/Thrall/
    Cordana/Maraad duplication, per this repo's own recent commit history) -
    the one category in this audit pass with an unambiguous, mechanically
    safe fix (delete every row but the lowest guid), so it is what
    fix_proposals.py acts on. Reports one finding per cluster of mutually-
    close spawns, not one per pair, so N stacked duplicates produce one
    finding, not C(N,2)."""
    findings = []
    ids = sorted(set(entries.values()))
    if not ids:
        return findings
    id_list = ",".join(esc(i) for i in ids)
    rows = db.query(
        f"SELECT guid, id, map, position_x, position_y, position_z "
        f"FROM {spawn_table} WHERE id IN ({id_list}) ORDER BY id, map"
    )
    by_key = {}
    for guid, entry_id, map_id, x, y, z in rows:
        by_key.setdefault((entry_id, map_id), []).append(
            (int(guid), float(x), float(y), float(z))
        )
    for (entry_id, map_id), spawns in by_key.items():
        for cluster in _cluster_by_proximity(spawns, DUPLICATE_DIST_THRESHOLD):
            cluster.sort(key=lambda s: s[0])
            guids = [s[0] for s in cluster]
            keep_guid = guids[0]
            remove_guids = guids[1:]
            spread = max(
                ((a[1] - b[1]) ** 2 + (a[2] - b[2]) ** 2 + (a[3] - b[3]) ** 2) ** 0.5
                for a in cluster for b in cluster
            )
            findings.append(Finding(
                category=f"{subject_type}_duplicate_spawn", severity=SEVERITY_LIKELY,
                subject_type=subject_type, subject_id=str(entry_id), faction="n/a",
                title=f"entry {entry_id} on map {map_id}: {len(cluster)} spawn rows "
                      f"(guids {', '.join(map(str, guids))}) within "
                      f"{DUPLICATE_DIST_THRESHOLD} units of each other (max spread "
                      f"{spread:.2f}) - likely duplicate spawns",
                evidence=f"{len(cluster)} {spawn_table} rows for entry {entry_id} on map "
                         f"{map_id} are mutually within {DUPLICATE_DIST_THRESHOLD} units - "
                         f"the same class of issue as the Cost of War Khadgar/Thrall/"
                         f"Cordana/Maraad duplication already fixed in this repo's commit "
                         f"history. Likely rather than verified: closely-clustered spawns "
                         f"of the same entry can be intentional (e.g. a tight formation), "
                         f"so this needs a human to confirm before any row is removed. If "
                         f"confirmed, the proposed fix keeps the lowest guid ({keep_guid}) "
                         f"and removes the rest ({', '.join(map(str, remove_guids))}).",
                source_refs=[f"{spawn_table}.guid={g}" for g in guids],
            ))
    return findings


# --------------------------------------------------------------------------
# Phase-bit static overlap check (no DB needed - pure source analysis)
# --------------------------------------------------------------------------

def check_phase_bits(phases: dict, header_text: str) -> list:
    findings = []
    by_value = {}
    for name, value in phases.items():
        by_value.setdefault(value, []).append(name)

    # Which overlaps are already documented with an explicit "Also PhaseX"
    # comment in the header (verified by direct read of tanaan_jungle.h).
    documented_pairs = set()
    for m in re.finditer(r"(\w+)\s*=\s*0x[0-9A-Fa-f]+,?\s*///<[^\n]*\(\s*Also\s+(\w+)", header_text):
        a, b = m.group(1), m.group(2)
        documented_pairs.add(frozenset((a, b)))

    for value, names in sorted(by_value.items()):
        if len(names) < 2:
            continue
        is_documented = any(set(dp).issubset(set(names)) for dp in documented_pairs)
        severity = SEVERITY_NONE if is_documented else SEVERITY_LIKELY
        findings.append(Finding(
            category="phase_bit_overlap", severity=severity,
            subject_type="phase_bit", subject_id=hex(value), faction="n/a",
            title=f"Phase bit {hex(value)} is shared by: {', '.join(names)}",
            evidence=(
                "This reuse is explicitly documented with an 'Also PhaseX' comment in "
                "tanaan_jungle.h - two names for the same bit, intentional aliasing."
                if is_documented else
                "This reuse has NO 'Also PhaseX' documentation comment in "
                "tanaan_jungle.h. Two differently-named phase constants silently "
                "sharing a bit value means turning one on/off also turns the other "
                "on/off - if that's not intended, content gated on one name could "
                "unexpectedly appear/disappear when the other is toggled. Flagged as "
                "likely rather than verified since aliasing could still be an "
                "intentional-but-undocumented reuse."
            ),
            source_refs=[f"tanaan_jungle.h ({', '.join(names)} = {hex(value)})"],
        ))
    return findings


# --------------------------------------------------------------------------
# Report writers
# --------------------------------------------------------------------------

def write_json(findings: list, meta: dict, path: Path):
    path.write_text(json.dumps({
        "meta": meta,
        "findings": [asdict(f) for f in findings],
    }, indent=2), encoding="utf-8")


def write_csv(findings: list, path: Path):
    with path.open("w", newline="", encoding="utf-8") as fh:
        writer = csv.writer(fh)
        writer.writerow(["category", "severity", "subject_type", "subject_id", "faction", "title"])
        for f in findings:
            writer.writerow([f.category, f.severity, f.subject_type, f.subject_id, f.faction, f.title])


def write_markdown(findings: list, meta: dict, path: Path):
    buf = io.StringIO()
    buf.write(f"# Tanaan Bulk Audit Report\n\n")
    buf.write(f"Generated: {meta['generated_at']}\n\n")
    buf.write(f"Source DB: `{meta['db_host']}:{meta['db_port']}/{meta['db_database']}` "
              f"({meta['query_count']} read-only queries issued)\n\n")

    counts = {}
    for f in findings:
        counts[f.severity] = counts.get(f.severity, 0) + 1
    buf.write("## Summary\n\n")
    for sev in (SEVERITY_VERIFIED, SEVERITY_LIKELY, SEVERITY_UNRESOLVED, SEVERITY_NONE):
        buf.write(f"- **{sev}**: {counts.get(sev, 0)}\n")
    buf.write("\n")

    for sev in (SEVERITY_VERIFIED, SEVERITY_LIKELY, SEVERITY_UNRESOLVED, SEVERITY_NONE):
        sev_findings = [f for f in findings if f.severity == sev]
        if not sev_findings:
            continue
        buf.write(f"## {sev} ({len(sev_findings)})\n\n")
        for f in sev_findings:
            buf.write(f"### [{f.category}] {f.title}\n\n")
            buf.write(f"- Subject: {f.subject_type} `{f.subject_id}` (faction: {f.faction})\n")
            buf.write(f"- Evidence: {f.evidence}\n")
            if f.source_refs:
                buf.write(f"- Source refs: {', '.join(f.source_refs)}\n")
            buf.write("\n")

    path.write_text(buf.getvalue(), encoding="utf-8")


# --------------------------------------------------------------------------
# Main
# --------------------------------------------------------------------------

def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--quest-id", type=int, default=None)
    ap.add_argument("--npc-entry", type=int, default=None)
    ap.add_argument("--go-entry", type=int, default=None)
    ap.add_argument("--category", type=str, default=None)
    ap.add_argument("--faction", choices=["horde", "alliance", "both", "n/a"], default=None)
    ap.add_argument("--out-dir", type=Path, default=REPO_ROOT / "tools/tanaan_audit/out")
    ap.add_argument("--mysql-exe", type=str, default=None)
    ap.add_argument("--conf", type=Path, default=WORLDSERVER_CONF if WORLDSERVER_CONF.exists() else WORLDSERVER_CONF_DIST)
    args = ap.parse_args()

    mysql_exe = find_mysql_exe(args.mysql_exe)
    db = WorldDB.from_worldserver_conf(args.conf, mysql_exe)

    header_text = TANAAN_H.read_text(encoding="utf-8", errors="replace")
    cpp_text = TANAAN_CPP.read_text(encoding="utf-8", errors="replace")
    namespaces = load_tanaan_ids()
    registered_names = load_registered_scriptnames(cpp_text)
    summoned = load_summoned_entries(cpp_text)

    quests = namespaces.get("TanaanQuests", {})
    creatures = namespaces.get("TanaanCreatures", {})
    gameobjects = namespaces.get("TanaanGameObjects", {})
    phases = namespaces.get("TanaanPhases", {})

    findings = []
    findings += check_quests(db, quests)
    findings += check_entities(db, creatures, "creature_template", "creature",
                                registered_names, summoned, "creature")
    findings += check_entities(db, gameobjects, "gameobject_template", "gameobject",
                                registered_names, summoned, "gameobject")
    findings += check_duplicate_spawns(db, creatures, "creature", "creature")
    findings += check_duplicate_spawns(db, gameobjects, "gameobject", "gameobject")
    findings += check_phase_bits(phases, header_text)

    # Filtering.
    if args.quest_id is not None:
        findings = [f for f in findings if f.subject_type == "quest" and f.subject_id == str(args.quest_id)]
    if args.npc_entry is not None:
        findings = [f for f in findings if f.subject_type == "creature" and f.subject_id == str(args.npc_entry)]
    if args.go_entry is not None:
        findings = [f for f in findings if f.subject_type == "gameobject" and f.subject_id == str(args.go_entry)]
    if args.category:
        findings = [f for f in findings if f.category == args.category]
    if args.faction:
        findings = [f for f in findings if f.faction == args.faction]

    args.out_dir.mkdir(parents=True, exist_ok=True)
    meta = {
        "generated_at": datetime.now(timezone.utc).isoformat(),
        "db_host": db.host, "db_port": db.port, "db_database": db.database,
        "query_count": db.query_count,
        "quest_count": len(quests), "creature_count": len(creatures),
        "gameobject_count": len(gameobjects), "phase_bit_count": len(phases),
        "finding_count": len(findings),
    }
    write_json(findings, meta, args.out_dir / "tanaan_audit.json")
    write_csv(findings, args.out_dir / "tanaan_audit.csv")
    write_markdown(findings, meta, args.out_dir / "TANAAN_AUDIT_REPORT.md")

    print(f"{len(findings)} findings ({db.query_count} read-only queries). "
          f"Reports written to {args.out_dir}")
    for sev in (SEVERITY_VERIFIED, SEVERITY_LIKELY, SEVERITY_UNRESOLVED, SEVERITY_NONE):
        print(f"  {sev}: {sum(1 for f in findings if f.severity == sev)}")


if __name__ == "__main__":
    sys.exit(main())
