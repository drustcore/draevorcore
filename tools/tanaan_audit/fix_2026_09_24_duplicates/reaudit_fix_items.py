"""Read-only re-audit of the 2026-09-24 Tanaan Jungle Intro duplicate-NPC fix (map 1265).
Usage (repo root): python tools/tanaan_audit/fix_2026_09_24_duplicates/reaudit_fix_items.py <mysql cnf>"""
import collections, math, subprocess, sys

MYSQL = r"C:\Program Files\MySQL\MySQL Server 5.7\bin\mysql.exe"


def q(sql):
    out = subprocess.run([MYSQL, f"--defaults-extra-file={sys.argv[1]}", "--batch", "-N"], input=sql, capture_output=True, text=True)
    if out.returncode:
        raise SystemExit(out.stderr)
    return [l.split("\t") for l in out.stdout.splitlines()]


one = lambda sql: (q(sql) or [[None]])[0][0]
SRC = open("src/server/scripts/Draenor/TanaanIntro/tanaan_jungle.cpp", encoding="utf-8", errors="replace").read()

RESTORED = {1383739: 6145, 1384260: 2097152, 10124133: 2097152, 1384250: 2097152, 1384242: 2097152, 1384251: 2097152,
            1384248: 2097152, 1384240: 2097152, 1384244: 2097152, 1384247: 2097152, 1384259: 2097152, 10202712: 2097152,
            1385100: 8388608, 1384276: 2097152, 1385102: 2097152}
live = dict((int(g), int(p)) for g, p in q(f"SELECT guid, phaseMask FROM creature WHERE guid IN ({','.join(map(str, RESTORED))})"))


def surplus_stacks():
    """same-entry spawns within 1.5 yd beyond what uwow has at that spot"""
    rows = [(int(g), int(e), float(x), float(y), float(z)) for g, e, x, y, z in
            q("SELECT guid, id, position_x, position_y, position_z FROM creature WHERE map = 1265")]
    uw = collections.defaultdict(list)
    for e, x, y, z in q("SELECT id, position_x, position_y, position_z FROM uwow.creature WHERE map = 1265"):
        uw[int(e)].append((float(x), float(y), float(z)))
    by = collections.defaultdict(list)
    for r in rows:
        by[r[1]].append(r)
    extra = 0
    for e, rs in by.items():
        seen = set()
        for i, a in enumerate(sorted(rs)):
            if a[0] in seen:
                continue
            grp = [a] + [b for b in sorted(rs)[i + 1:] if b[0] not in seen and math.dist(a[2:], b[2:]) <= 1.5]
            seen.update(b[0] for b in grp)
            n_uw = sum(1 for p in uw.get(e, []) if math.dist(p, a[2:]) <= 1.5)
            extra += max(0, len(grp) - max(n_uw, 1))
    return extra


checks = [
    ("T1", "15 story-step phase masks restored (2026_09_06_00 ... _07 values)", live == RESTORED),
    ("T2", "no same-entry stack on map 1265 exceeds uwow's count at that spot", surplus_stacks() == 0),
    ("T2", "Grommash 82624, Moriccalas 81990 and Khadgar 78560 (4226, -2812) each once at their spot",
     one("SELECT COUNT(*) FROM creature WHERE id=82624 AND map=1265 AND POW(position_x-(SELECT position_x FROM creature WHERE guid=1383622),2)+POW(position_y-(SELECT position_y FROM creature WHERE guid=1383622),2) < 4") == "1"
     and one("SELECT COUNT(*) FROM creature WHERE id=81990 AND map=1265 AND POW(position_x-(SELECT position_x FROM creature WHERE guid=1384954),2)+POW(position_y-(SELECT position_y FROM creature WHERE guid=1384954),2) < 4") == "1"
     and one("SELECT COUNT(*) FROM creature WHERE id=78560 AND map=1265 AND POW(position_x-4226,2)+POW(position_y+2812,2) < 9") == "1"),
    ("T3", "only the quest-giver Yrel 79794 at the start of the Yrel escort; turn-in Yrel 1384305 kept",
     one("SELECT COUNT(*) FROM creature WHERE id IN (78994,79794) AND map=1265 AND POW(position_x-4613,2)+POW(position_y+2469,2) < 36") == "1"
     and one("SELECT COUNT(*) FROM creature WHERE guid=1384305") == "1"),
    ("T4", "quest-giver Yrel phase also cleared once the Yrel quest is rewarded",
     "p_Player->GetQuestStatus(TanaanQuests::QuestYrelTanaan) == QUEST_STATUS_REWARDED" in SRC),
    ("T5", "arena Khadgar 78560 (uwow 258746) spawned in PhaseArenaOrcs; arena entry moves players still outside",
     q("SELECT id, phaseMask FROM creature WHERE guid=610112862") == [["78560", "131072"]]
     and "static Position TanaanEnterKargathArena(Player* p_Player)" in SRC
     and SRC.count("Position l_Pos = TanaanEnterKargathArena(") == 2),
    ("T6", "Yrel turn-in hub: no two of Yrel/Maladaar/Liadrin within 4 yd; turn-in Yrel in PhaseYrelQuestTaker",
     one("SELECT COUNT(*) FROM creature a JOIN creature b ON a.guid < b.guid WHERE a.guid IN (1384305,1384276,10202712) "
         "AND b.guid IN (1384305,1384276,10202712) AND POW(a.position_x-b.position_x,2)+POW(a.position_y-b.position_y,2) < 16") == "0"
     and one("SELECT phaseMask FROM creature WHERE guid=1384305") == "16777216"
     and SRC.count("PhaseYrelQuestTaker") >= 2),
    ("T7", "Bled Dry hub faction givers hide from the other faction (Korag/Ashka Horde, Taag/Rephuura Alliance)",
     "struct npc_tanaan_faction_quest_giverAI" in SRC
     and SRC.count("new npc_tanaan_faction_quest_giverAI(p_Creature, TEAM_HORDE)") == 2
     and SRC.count("new npc_tanaan_faction_quest_giverAI(p_Creature, TEAM_ALLIANCE)") == 2),
    ("kept", "crowds uwow also stacks are kept (Blackrock/Iron Grunt, arena brawlers)",
     one("SELECT COUNT(*) FROM creature WHERE guid IN (1384500,1384573,1384841,1384863,610112004,610112006)") == "6"),
]
ok = 0
for tag, text, res in checks:
    ok += bool(res)
    print(f"[{'PASS' if res else 'FAIL'}] {tag:5} {text}")
print(f"\n{ok}/{len(checks)} pass")
