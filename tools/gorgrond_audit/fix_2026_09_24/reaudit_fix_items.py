"""Read-only re-audit of every item handled by the 2026-09-24 Gorgrond fix pass.

Besides the per-item data checks it runs a small reachability check for the quests the
pass touched: starter and ender spawned on map 1116 in a phase the player has (1 / 65535),
effective npcflag with QUESTGIVER (spawn value if non-zero, else template -
ObjectMgr::ChooseCreatureFlags), and a credit source for every NPC objective.
Usage (repo root): python tools/gorgrond_audit/fix_2026_09_24/reaudit_fix_items.py <mysql cnf>"""
import struct, subprocess, sys

MYSQL = r"C:\Program Files\MySQL\MySQL Server 5.7\bin\mysql.exe"


def q(sql):
    out = subprocess.run([MYSQL, f"--defaults-extra-file={sys.argv[1]}", "--batch", "-N"], input=sql, capture_output=True, text=True)
    if out.returncode:
        raise SystemExit(out.stderr)
    return [l.split("\t") for l in out.stdout.splitlines()]


one = lambda sql: (q(sql) or [[None]])[0][0]
src = lambda p: open(p, encoding="utf-8", errors="replace").read()
MISC = src("src/server/game/Handlers/MiscHandler.cpp")
GOR = src("src/server/scripts/Draenor/gorgrond.cpp")


def dbc_ids(path):
    d = open(path, "rb").read()
    n, f, rs, _ = struct.unpack_from("<4I", d, 4)
    return {struct.unpack_from("<I", d, 20 + i * rs)[0] for i in range(n)}


VEHICLES = dbc_ids("build/bin/RelWithDebInfo/data/dbc/Vehicle.dbc")
SAI_CREDIT = {int(r[0]) for r in q("SELECT action_param1 FROM smart_scripts WHERE action_type=33")}


def npc_ok(entry, need_flag):
    """spawned in a phase-1-visible spawn on 1116 with the npcflag bit"""
    rows = q(f"SELECT c.npcflag, t.npcflag FROM creature c JOIN creature_template t ON t.entry=c.id "
             f"WHERE c.id={entry} AND c.map=1116 AND c.phaseMask & 1")
    return any((int(s) or int(t)) & need_flag for s, t in rows)


def quest_reachable(quest):
    st = [int(r[0]) for r in q(f"SELECT id FROM creature_queststarter WHERE quest={quest}")]
    en = [int(r[0]) for r in q(f"SELECT id FROM creature_questender WHERE quest={quest}")]
    objs = q(f"SELECT Type, ObjectID FROM quest_template_objective WHERE QuestID={quest}")
    credit = all(int(t) != 0 or int(o) in SAI_CREDIT or str(o) in MISC or str(o) in GOR or
                 one(f"SELECT COUNT(*) FROM creature WHERE id={o}") != "0" or
                 one(f"SELECT COUNT(*) FROM creature_template WHERE KillCredit1={o} OR KillCredit2={o}") != "0"
                 for t, o in objs)
    return any(npc_ok(e, 2) for e in st) and any(npc_ok(e, 2) for e in en) and credit


checks = [
    ("GR1", "6 quest-giver spawns inherit the template npcflag (0)",
     q("SELECT COUNT(*) FROM creature WHERE guid IN (1440268,1440460,1443360,1441615,10600026,20500914) AND npcflag=0") == [["6"]]),
    ("GR1", "their templates have UNIT_NPC_FLAG_QUESTGIVER",
     q("SELECT COUNT(*) FROM creature_template WHERE entry IN (75136,81588,82732,76688) AND npcflag & 2") == [["4"]]),
    ("GR2", "Glirin 85130 spawned once (guid 610112861, map 1116, phase 1)",
     q("SELECT guid,map,phaseMask FROM creature WHERE id=85130") == [["610112861", "1116", "1"]]),
    ("GR2", "35650/35651/35652/35654 reachable (starter, ender, credit)", all(quest_reachable(x) for x in (35650, 35651, 35652, 35654))),
    ("GR3", "Tunneling 81493/81607/81608 are vehicles known to Vehicle.dbc, SmartAI",
     all(int(v) in VEHICLES and a == "SmartAI" for v, a in q("SELECT VehicleId, AIName FROM creature_template WHERE entry IN (81493,81607,81608)"))
     and one("SELECT COUNT(*) FROM creature_template WHERE entry IN (81493,81607,81608) AND VehicleId<>0") == "3"),
    ("GR3", "12 SmartAI rows + 7 action-list rows, no unsupported action 207",
     one("SELECT COUNT(*) FROM smart_scripts WHERE entryorguid IN (81493,81607,81608) AND source_type=0") == "12"
     and one("SELECT COUNT(*) FROM smart_scripts WHERE entryorguid IN (8149300,8160700,8160800) AND source_type=9") == "7"
     and one("SELECT COUNT(*) FROM smart_scripts WHERE entryorguid IN (81493,81607,81608,8149300,8160700,8160800) AND action_type=207") == "0"),
    ("GR3", "credits 81646/81647/81648 given to the rider (action 33, target 23)",
     one("SELECT COUNT(*) FROM smart_scripts WHERE action_type=33 AND target_type=23 AND action_param1 IN (81646,81647,81648)") == "3"),
    ("GR3", "19 waypoints; every WAYPOINT_ENDED point exists",
     one("SELECT COUNT(*) FROM waypoints WHERE entry IN (81493,81607,81608)") == "19"
     and one("SELECT COUNT(*) FROM smart_scripts s WHERE s.event_type=58 AND s.entryorguid IN (81493,81607,81608) "
             "AND NOT EXISTS (SELECT 1 FROM waypoints w WHERE w.entry=s.entryorguid AND w.pointid=s.event_param1)") == "0"),
    ("GR3", "first tunnel 231880 cast by the player (go_gorgrond_goren_tunnel)",
     one("SELECT ScriptName FROM gameobject_template WHERE entry=231880") == "go_gorgrond_goren_tunnel"
     and "class go_gorgrond_goren_tunnel" in GOR and "new go_gorgrond_goren_tunnel();" in GOR),
    ("GR3", "35041 / 36209 tunnel objectives now have a credit source",
     {81646, 81647, 81648} <= SAI_CREDIT),
    ("GR4", "Drafting Table 81119: gossip menu 100005, spawn npcflag GOSSIP without spellclick",
     one("SELECT gossip_menu_id FROM creature_template WHERE entry=81119") == "100005"
     and one("SELECT npcflag FROM creature WHERE guid=1440450") == "1"),
    ("GR4", "menu 100005 still has its two options (npc_option_npcflag 1)",
     one("SELECT COUNT(*) FROM gossip_menu_option WHERE menu_id=100005 AND npc_option_npcflag=1") == "2"),
    ("GR4", "MiscHandler: 81119 -> quest 35063 / credit 81119; Durotan 74594 -> 35151 kept",
     "unit->GetEntry() == 74594 || unit->GetEntry() == 81119" in MISC
     and "unit->GetEntry() == 81119 ? 35063 : 35151" in MISC and "KilledMonsterCredit(l_CreditEntry)" in MISC),
    ("GR4", "35063 reachable (starter, ender, credit)", quest_reachable(35063)),
    ("GR5", "no inert phase_definitions left in 6721",
     one("SELECT COUNT(*) FROM phase_definitions WHERE zoneId=6721 AND phasemask=0 AND phaseId=0 AND terrainswapmap=0") == "0"),
    ("GR5", "the 3 real 6721 definitions (36, 37, 57) kept",
     q("SELECT entry,phasemask FROM phase_definitions WHERE zoneId=6721 ORDER BY entry") == [["36", "4"], ["37", "2"], ["57", "2"]]),
    ("GR6", "82476 ends 35647, 85431 ends 36441",
     one("SELECT COUNT(*) FROM creature_questender WHERE (id=82476 AND quest=35647) OR (id=85431 AND quest=36441)") == "2"),
    ("GR7", "Horde 35557 offered by Command Boards 232416/233291/237022 (spawned on 1152/1153/1330)",
     one("SELECT COUNT(*) FROM gameobject_queststarter WHERE quest=35557 AND id IN (232416,233291,237022)") == "3"
     and one("SELECT COUNT(DISTINCT id) FROM gameobject WHERE id IN (232416,233291,237022) AND map IN (1152,1153,1330)") == "3"
     and npc_ok(74594, 2)),
    ("GR8", "Birchus 82302: SmartAI, on accepting 33706 / 36443 says ritual line 3 and gives credit 82384",
     one("SELECT AIName FROM creature_template WHERE entry=82302") == "SmartAI"
     and one("SELECT COUNT(*) FROM smart_scripts WHERE entryorguid=82302 AND source_type=0 AND event_type=19 "
             "AND event_param1 IN (33706,36443) AND ((action_type=33 AND action_param1=82384) OR (action_type=1 AND action_param1=3)) AND target_type=7") == "4"
     and one("SELECT COUNT(*) FROM creature_text WHERE entry=82302 AND groupid=3") == "1"),
    ("GR8", "33706 / 36443 reachable (starter, ender, credit)", quest_reachable(33706) and quest_reachable(36443)),
    ("GR9", "Champion's Honor: 164012 + 10 summon spells keep their script names, all 5 C++ scripts exist and are registered",
     one("SELECT COUNT(*) FROM spell_script_names WHERE (spell_id=164012 AND ScriptName='spell_outpost_champions_honor') OR "
         "(spell_id IN (163869,164107,164123,164139,164151,164213,164221,164407,164415,164420) AND ScriptName='spell_outpost_champions_honor_summon')") == "11"
     and all(f'("{n}")' in GOR and f"new {n}();" in GOR for n in ("spell_outpost_champions_honor", "spell_outpost_champions_honor_summon",
                                                                  "npc_outpost_champions_honor_helper", "go_gorgrond_beatface_boulder",
                                                                  "npc_gorgrond_beatface_boulder_breaker"))),
    ("GR9", "all 10 Arena Champions use npc_outpost_champions_honor_helper",
     one("SELECT COUNT(*) FROM creature_template WHERE entry IN (81259,81260,81262,81263,81264,81265,81266,81372,86652,86663) "
         "AND ScriptName='npc_outpost_champions_honor_helper'") == "10"),
    ("GR9", "boulders 232258/236256/236717 and Beatface 82296/86303 have the new scripts",
     one("SELECT COUNT(*) FROM gameobject_template WHERE entry IN (232258,236256,236717) AND ScriptName='go_gorgrond_beatface_boulder'") == "3"
     and one("SELECT COUNT(*) FROM creature_template WHERE entry IN (82296,86303) AND ScriptName='npc_gorgrond_beatface_boulder_breaker'") == "2"),
    ("GR9", "Large Boulder spawned within 20 yd of the 36438 quest POI",
     one("SELECT COUNT(*) FROM gameobject WHERE id=232258 AND map=1116 AND phaseMask & 1 AND POW(position_x-6788,2)+POW(position_y-910,2) < 400") == "1"),
    ("GR9", "Beatface vs. Boulder givers 85432 (36438) / 85089 (33662) + Champion's Honor condition + Beatface line",
     one("SELECT COUNT(*) FROM creature_queststarter WHERE (id=85432 AND quest=36438) OR (id=85089 AND quest=33662)") == "2"
     and one("SELECT COUNT(*) FROM conditions WHERE SourceTypeOrReferenceId=19 AND SourceEntry IN (36438,33662) AND ConditionTypeOrReference=25 AND ConditionValue1=164012") == "2"
     and one("SELECT COUNT(*) FROM creature_text WHERE entry=82296 AND groupid=3") == "1"),
    ("GR9", "36438 reachable (starter, ender, credit)", quest_reachable(36438)),
    ("kept", "Horde 35151 reachable (Durotan path unchanged)", quest_reachable(35151)),
    ("kept", "36368 Lost Lumberjack still Alliance-only (2026_09_13_74, deliberate)",
     one("SELECT RequiredRaces FROM quest_template WHERE Id=36368") == "18875469"),
    ("kept", "35050 Rescue Rangari objectives stay type 3 (script credits NPC_INTERACT)",
     one("SELECT COUNT(*) FROM quest_template_objective WHERE QuestID=35050 AND Type=3") == "3"
     and GOR.count("QUEST_OBJECTIVE_TYPE_NPC_INTERACT") >= 3),
]
ok = 0
for tag, text, res in checks:
    ok += bool(res)
    print(f"[{'PASS' if res else 'FAIL'}] {tag:5} {text}")
print(f"\n{ok}/{len(checks)} pass")
