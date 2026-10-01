"""Read-only re-audit of the 2026-09-25 Frostfire Ridge fixes (quest loot, NPCs under the ground, quest givers).
Usage (repo root): python tools/frostfire_audit/fix_2026_09_25/reaudit_fix_items.py <mysql cnf>"""
import os, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from terrain_height import height  # noqa: E402
from navmesh_height import heights as nav  # noqa: E402

MYSQL = r"C:\Program Files\MySQL\MySQL Server 5.7\bin\mysql.exe"


def q(sql):
    out = subprocess.run([MYSQL, f"--defaults-extra-file={sys.argv[1]}", "--batch", "-N", "draenorcore_world"], input=sql.encode(), capture_output=True)
    if out.returncode:
        raise SystemExit(out.stderr.decode(errors="replace"))
    rows = [l.rstrip("\r") for l in out.stdout.decode("utf-8", errors="replace").split("\n")]
    return [l.split("\t") for l in rows if l]


def chance(entry, item):
    r = q(f"SELECT ROUND(ChanceOrQuestChance, 4) FROM creature_loot_template WHERE entry = {entry} AND item = {item}")
    return float(r[0][0]) if r else None


def on_walkable(guid):
    """Z within 0.5 yd of a navmesh layer (floors of buildings, where the .map terrain lies above or below)."""
    r = q(f"SELECT position_x, position_y, position_z FROM creature WHERE guid = {guid}")
    return bool(r) and any(abs(float(r[0][2]) - h) <= 0.5 for h, a, f in nav(1116, float(r[0][0]), float(r[0][1])))


def on_ground(guid):
    r = q(f"SELECT position_x, position_y, position_z FROM creature WHERE guid = {guid}")
    return bool(r) and -0.05 <= float(r[0][2]) - height(1116, float(r[0][0]), float(r[0][1])) <= 1.0


checks = [
    ("FF1", "Eatercology: Burning Slagmaw drops Mote of Frostfire at -7.4891 (was -0.22)", chance(72348, 102091) == -7.4891),
    ("FF2", "Tar Get of Opportunity: Black Tar has lootid 77103 and drops Glob of Sticky Tar (-45.1047)",
     q("SELECT lootid FROM creature_template WHERE entry = 77103") == [["77103"]] and chance(77103, 109080) == -45.1047),
    ("FF3", "Lurkers: Engorged Ice Lurker has lootid 80030 and drops Dose of Lurker Venom (-22.8261)",
     q("SELECT lootid FROM creature_template WHERE entry = 80030") == [["80030"]] and chance(80030, 110226) == -22.8261),
    ("FF4", "Dorogg the Ruthless drops the quest-starting items 114965 / 114973 without the quest (positive chance)",
     chance(74254, 114965) == 15.7895 and chance(74254, 114973) == 18.1959),
    ("FF5", "From Their Cold Dead Hands: Grimfrost Wolfslayer chance -0.7153 (was 0)", chance(72953, 115590) == -0.7153),
    ("FF6", "Smeltcraft: Fomic Ore Deposit 226872 uses quest loot 51463 (Fomic Ore at -100, so the chest is quest-activated) and is consumable",
     q("SELECT data1, data3 FROM gameobject_template WHERE entry = 226872") == [["51463", "1"]]
     and [float(r[0]) for r in q("SELECT ChanceOrQuestChance FROM gameobject_loot_template WHERE entry = 51463 AND item = 108492")] == [-100.0]),
    ("K1", "Kron 72631 (Fury of Frostfire kill objective) at the sniffed objective POI (6641, 3238) on the ground; the user's Eatercology Draka kept",
     q("SELECT id, ROUND(position_x, 2), ROUND(position_y, 2) FROM creature WHERE guid IN (610113001, 610113002) ORDER BY guid")
     == [["72230", "7063.60", "2982.09"], ["72631", "6641.00", "3238.00"]]
     and on_ground(610113001) and on_ground(610113002)),
    ("GZ1", "Gazlowe 77928 at the sniffed Thunder Pass POIs: (6027, 2725) ends 34034 / starts 34035, (5984, 2613) ends 34035 / starts 34040-34041; on the ground",
     q("SELECT guid, ROUND(position_x), ROUND(position_y) FROM creature WHERE id = 77928 ORDER BY guid")
     == [["610111976", "6027", "2725"], ["610113003", "5984", "2613"]]
     and on_ground(610111976) and on_ground(610113003)),
    ("GE1", "Goblin Engineer 78323 at the sniffed giver points (6033, 2219), (6393, 2251, fortress floor) and the user's spot (6226, 2236); starts 34039, 34042, 34078",
     q("SELECT guid, ROUND(position_x), ROUND(position_y) FROM creature WHERE id = 78323 ORDER BY guid")
     == [["610111977", "6033", "2219"], ["610113004", "6393", "2251"], ["610113005", "6226", "2236"]]
     and on_ground(610111977) and on_walkable(610113004) and on_ground(610113005)
     and q("SELECT quest FROM creature_queststarter WHERE id = 78323 ORDER BY quest") == [["34039"], ["34042"], ["34078"]]),
    ("PD1", "34078 Payment Due for Services Rendered is auto-complete (0x100000, user request; escort objective has no source)",
     q("SELECT Flags FROM quest_template WHERE Id = 34078") == [[str(33554432 | 0x100000)]]),
    ("POI1", "34039 turn-in POI (blob 0, objective -1) is one point at the working Goblin Engineer (6033, 2219)",
     q("SELECT idx, x, y FROM quest_poi_points WHERE questId = 34039 AND id = 0") == [["0", "6033", "2219"]]),
    ("AW1", "36136 Awakening: Choluna 88530 at the sniffed turn-in POI (7245, 1719) on the ground, ends 36136 / starts 36342, gossip hello -> credit 84185",
     q("SELECT ROUND(position_x), ROUND(position_y), npcflag FROM creature WHERE guid = 610113006 AND id = 88530") == [["7245", "1719", "3"]]
     and on_ground(610113006)
     and q("SELECT quest FROM creature_questender WHERE id = 88530") == [["36136"]]
     and q("SELECT quest FROM creature_queststarter WHERE id = 88530") == [["36342"]]
     and q("SELECT AIName FROM creature_template WHERE entry = 88530") == [["SmartAI"]]
     and q("SELECT event_type, action_type, action_param1, target_type FROM smart_scripts WHERE entryorguid = 88530 AND source_type = 0")
     == [["64", "33", "84185", "7"]]),
    ("PF1", "36342 Primal Fury: Rokhan / Gorgorek / Azuka / Choluna / Witness bunny spawned on the ground at the sniffed POIs, each gives its credit",
     all(on_ground(g) for g in range(610113007, 610113012))
     and q("SELECT id FROM creature WHERE guid BETWEEN 610113007 AND 610113011 ORDER BY guid") == [["85054"], ["85042"], ["85046"], ["85334"], ["85238"]]
     and q("SELECT entryorguid, event_type, action_param1 FROM smart_scripts WHERE source_type = 0 AND action_type = 33 AND entryorguid IN (85054, 85042, 85046, 85334, 85238) ORDER BY entryorguid")
     == [["85042", "64", "85042"], ["85046", "64", "85046"], ["85054", "64", "85054"], ["85238", "10", "85238"], ["85334", "64", "85334"]]
     and q("SELECT ConditionTypeOrReference, ConditionValue1 FROM conditions WHERE SourceTypeOrReferenceId = 22 AND SourceEntry = 85238") == [["9", "36342"]]),
    ("AW2", "36136 Awakening: Duurg's POI blob (2) is tied to his objective (Index 1), not to 'Speak to Choluna'",
     q("SELECT ObjectiveIndex FROM quest_poi WHERE QuestID = 36136 AND BlobIndex = 2") == [["1"]]),
    ("Z1", "Farseer Drek'Thar 74330 (Fury of Frostfire giver) stands on the ground", on_ground(610111974)),
    ("Z2", "Frostwolf Champion 73097 (Where's My Wolf?! giver) stands on the ground", on_ground(610112528)),
    ("Z0", "Farseer's Rock Draka / Drek'Thar / Goren on the ground (garrison pass G21)", all(on_ground(g) for g in (610111971, 610111972, 610111973))),
    ("R1", "Goblin Engineer 78323 starts 34039 Wanted: Overlord Blackhammer and 34042 A Fellow Gearhead",
     q("SELECT quest FROM creature_queststarter WHERE id = 78323 AND quest IN (34039, 34042) ORDER BY quest") == [["34039"], ["34042"]]),
    ("R2", "Kal'gor the Honorable 74223 spawned (uwow / dump position) on the ground, ender of 32804 and 32929",
     q("SELECT id, ROUND(position_x, 2), ROUND(position_y, 2) FROM creature WHERE guid = 610113000") == [["74223", "6968.48", "4669.31"]]
     and on_ground(610113000)
     and q("SELECT quest FROM creature_questender WHERE id = 74223 ORDER BY quest") == [["32804"], ["32929"]]),
]
ok = 0
for tag, text, res in checks:
    ok += bool(res)
    print(f"[{'PASS' if res else 'FAIL'}] {tag:4} {text}")
print(f"\n{ok}/{len(checks)} pass")
