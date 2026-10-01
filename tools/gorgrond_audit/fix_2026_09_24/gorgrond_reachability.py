"""Read-only, zone-wide before/after check for Gorgrond quests.

For every quest in the audit scope it answers two questions with this core's rules:
  offerable - some starter (creature or GO) is spawned on map 1116 or a garrison map
              (1152/1153/1330 Horde, 1158/1159/1331 Alliance), visible to the base
              phase (phaseMask & 1), and, for a creature, its effective npcflag has
              UNIT_NPC_FLAG_QUESTGIVER (spawn npcflag if non-zero, else the template's -
              ObjectMgr::ChooseCreatureFlags)
  turn-in   - the same for some ender
"PRE-FIX" replays the values saved in db_backup/ over the live data (spawn npcflags of the
six quest givers, no Glirin 85130 spawn, no 82476/85431 ender rows, no 35557 Command Board
starters).
Quests that are not offered/ended by an NPC or GO are classified instead of flagged:
  hidden     - QUEST_FLAGS_AUTO_REWARDED 0x400 (tracking, treasure, vignette flags)
  bonus      - Method 3 (QUEST_METHOD_AUTO_SUBMITED, ObjectMgr::LoadBonusQuests: area bonus objectives)
  start via  - Item-sparse.db2 StartQuest, another quest's NextQuestIdChain, SmartAI action 7
               (ADD_QUEST), SpellEffect.dbc effect 150 (QUEST_START), quest ID literal in scripts
  no ender needed - Method 0 or QUEST_FLAGS_AUTOCOMPLETE 0x100000
Usage (repo root): python tools/gorgrond_audit/fix_2026_09_24/gorgrond_reachability.py <mysql cnf> <quest id file>
"""
import collections, glob, re, struct, subprocess, sys

MYSQL = r"C:\Program Files\MySQL\MySQL Server 5.7\bin\mysql.exe"


def q(sql):
    out = subprocess.run([MYSQL, f"--defaults-extra-file={sys.argv[1]}", "--batch", "-N"], input=sql, capture_output=True, text=True)
    if out.returncode:
        raise SystemExit(out.stderr)
    return [l.split("\t") for l in out.stdout.splitlines()]


ids = open(sys.argv[2]).read().strip().strip(",")
TITLE = {int(i): t for i, t in q(f"SELECT Id, Title FROM quest_template WHERE Id IN ({ids})")}
TMPL = {int(e): int(f) for e, f in q(f"SELECT entry, npcflag FROM creature_template WHERE entry IN "
                                    f"(SELECT id FROM creature_queststarter WHERE quest IN ({ids}) UNION SELECT id FROM creature_questender WHERE quest IN ({ids}))")}
SPAWNS = collections.defaultdict(list)   # entry -> [(guid, phaseMask, npcflag)]
for g, e, pm, nf in q(f"SELECT guid, id, phaseMask, npcflag FROM creature WHERE map IN (1116,1152,1153,1330,1158,1159,1331) AND id IN ({','.join(map(str, TMPL)) or 0})"):
    SPAWNS[int(e)].append((int(g), int(pm), int(nf)))
GO_VISIBLE = {int(e) for (e,) in q(f"SELECT DISTINCT id FROM gameobject WHERE map IN (1116,1152,1153,1330,1158,1159,1331) AND phaseMask & 1 AND id IN "
                                    f"(SELECT id FROM gameobject_queststarter WHERE quest IN ({ids}) UNION SELECT id FROM gameobject_questender WHERE quest IN ({ids}))")}


def rel(table):
    r = collections.defaultdict(set)
    for e, qu in q(f"SELECT id, quest FROM {table} WHERE quest IN ({ids})"):
        r[int(qu)].add(int(e))
    return r


CST, CEN, GST, GEN = rel("creature_queststarter"), rel("creature_questender"), rel("gameobject_queststarter"), rel("gameobject_questender")

PRE_NPCFLAG = {1440268: 128, 1440460: 128, 1443360: 128, 1441615: 128, 10600026: 128, 20500914: 1}


def state(pre):
    spawns = {e: [(g, pm, PRE_NPCFLAG.get(g, nf) if pre else nf) for g, pm, nf in v if not (pre and g == 610112861)] for e, v in SPAWNS.items()}
    cen = {k: set(v) for k, v in CEN.items()}
    if pre:
        cen[35647].discard(82476); cen[36441].discard(85431)
    gst = {k: (set(v) - {232416, 233291, 237022} if pre and k == 35557 else set(v)) for k, v in GST.items()}

    def npc(e):
        return any(pm & 1 and (nf or TMPL.get(e, 0)) & 2 for _, pm, nf in spawns.get(e, []))

    res = {}
    for x in TITLE:
        res[x] = (any(npc(e) for e in CST[x]) or bool(gst.get(x, set()) & GO_VISIBLE), any(npc(e) for e in cen.get(x, ())) or bool(GEN[x] & GO_VISIBLE))
    return res


def db2_start_quests(path):
    d = open(path, "rb").read()
    rc, fc, rs, _, _, _, _, mn, mx, _, _ = struct.unpack_from("<11I", d, 4)
    off = 48 + ((mx - mn + 1) * 6 if mx else 0)
    return {struct.unpack_from("<I", d, off + i * rs + 78 * 4)[0] for i in range(rc)} - {0}


def dbc_rows(path):
    d = open(path, "rb").read()
    n, f, rs, _ = struct.unpack_from("<4I", d, 4)
    return [struct.unpack_from(f"<{f}I", d, 20 + i * rs) for i in range(n)]


META = {int(i): (int(m), int(f)) for i, m, f in q(f"SELECT Id, Method, Flags FROM quest_template WHERE Id IN ({ids})")}
ITEM_START = db2_start_quests("build/bin/RelWithDebInfo/data/dbc/Item-sparse.db2")
CHAIN = {int(c) for (c,) in q("SELECT NextQuestIdChain FROM quest_template WHERE NextQuestIdChain <> 0")}
SAI_ADD = {int(a) for (a,) in q("SELECT action_param1 FROM smart_scripts WHERE action_type = 7")}
SPELL_START = {r[13] for r in dbc_rows("build/bin/RelWithDebInfo/data/dbc/SpellEffect.dbc") if r[2] == 150}
LIT = set()
for pat in ("src/server/scripts/**/*.cpp", "src/server/scripts/**/*.h", "src/server/scripts/**/*.hpp"):
    for fn in glob.glob(pat, recursive=True):
        LIT.update(int(x) for x in re.findall(r"\b\d{5}\b", open(fn, encoding="utf-8", errors="replace").read()))


def why_not(x, offer, end):
    m, f = META[x]
    if f & 0x400: return "hidden (auto-rewarded tracking flag)"
    if m == 3: return "bonus objective (area, Method 3)"
    out = []
    if not offer:
        via = [n for n, sset in (("item", ITEM_START), ("chain", CHAIN), ("SmartAI", SAI_ADD), ("spell", SPELL_START)) if x in sset]
        out.append(f"start via {'/'.join(via)}" if via else ("start: quest ID in scripts only" if x in LIT else "NO START"))
    if not end:
        out.append("no ender needed (auto-complete)" if m == 0 or f & 0x100000 else ("end: quest ID in scripts only" if x in LIT else "NO ENDER"))
    return "; ".join(out)


pre, post = state(True), state(False)
for label, s in (("PRE-FIX (backup values)", pre), ("LIVE (after fix)", post)):
    print(f"{label}: {len(s)} quests, offerable {sum(a for a, _ in s.values())}, turn-in possible {sum(b for _, b in s.values())}, "
          f"both {sum(a and b for a, b in s.values())}")
print("\nChanged by the fix:")
for x in sorted(TITLE):
    if pre[x] != post[x]:
        print(f"  {x} {TITLE[x][:40]:40} offerable {pre[x][0]} -> {post[x][0]}, turn-in {pre[x][1]} -> {post[x][1]}")
groups = collections.defaultdict(list)
for x in sorted(TITLE):
    if not all(post[x]):
        groups[why_not(x, *post[x])].append(x)
print("\nNot offered or not ended by a visible NPC/GO after the fix, by reason:")
for reason in sorted(groups, key=lambda r: ("NO " not in r, r)):
    print(f"  [{len(groups[reason])}] {reason}")
    if "NO " in reason or "scripts only" in reason:
        for x in groups[reason]:
            print(f"      {x} {TITLE[x][:50]}")
