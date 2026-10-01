"""Read-only re-audit of every item handled by the 2026-09-24 garrison fix pass.
Usage (repo root): python tools/garrison_audit/fix_2026_09_24/reaudit_fix_items.py <mysql cnf>"""
import subprocess, sys

MYSQL = r"C:\Program Files\MySQL\MySQL Server 5.7\bin\mysql.exe"


def q(sql):
    out = subprocess.run([MYSQL, f"--defaults-extra-file={sys.argv[1]}", "--batch", "-N"], input=sql, capture_output=True, text=True)
    if out.returncode:
        raise SystemExit(out.stderr)
    return [l.split("\t") for l in out.stdout.splitlines()]


src = lambda p: open(p, encoding="utf-8", errors="replace").read()
SMV = src("src/server/scripts/Draenor/draenor_shadowmoon_valley.cpp")
NPC = src("src/server/scripts/Draenor/Garrison/GarrisonNPC.cpp")
HMINE = src("src/server/scripts/Draenor/Garrison/Buildings/Horde/HFrostwallMines.cpp")
AMINE = src("src/server/scripts/Draenor/Garrison/Buildings/Alliance/ALunarfallExcavation.cpp")
FFR = src("src/server/scripts/Draenor/frostfire_ridge.cpp")
race_ids = open("tools/garrison_audit/fix_2026_09_24/race_fix_ids.txt").read().strip()
one = lambda sql: (q(sql) or [[None]])[0][0]
races = dict(q(f"SELECT Id,RequiredRaces FROM quest_template WHERE Id IN ({race_ids})"))
horde = {"36079", "36274", "36592", "36615", "38354"}

checks = [
    ("G1", "no inert phase_definitions left in 6719/6720",
     one("SELECT COUNT(*) FROM phase_definitions WHERE zoneId IN (6719,6720) AND phasemask=0 AND phaseId=0 AND terrainswapmap=0") == "0"),
    ("G2", "objective 272601 belongs to 34375 again", one("SELECT QuestID FROM quest_template_objective WHERE ID=272601") == "34375"),
    ("G2", "all 20 Tree Markings visible in phase 1", one("SELECT COUNT(*) FROM gameobject WHERE id=230527 AND map=1116 AND phaseMask & 1") == "20"),
    ("G3", "objective 271265 (33344, NPC 76238 x10) restored",
     q("SELECT QuestID,Type,ObjectID,Amount FROM quest_template_objective WHERE ID=271265") == [["33344", "0", "76238", "10"]]),
    ("G4", "35 garrison quests limited to their faction",
     len(races) == 35 and all(v == ("18875469" if k in horde else "33555378") for k, v in races.items())),
    ("G4 (kept)", "Fish Fight 34846 still available to both factions", one("SELECT RequiredRaces FROM quest_template WHERE Id=34846") == "0"),
    ("G5", "36615 MinLevel 100, 36592 MinLevel 90, 36706 MinLevel 90",
     q("SELECT MinLevel FROM quest_template WHERE Id IN (36592,36615,36706) ORDER BY Id") == [["90"], ["100"], ["90"]]),
    ("G5", "34824 What We Got requires 34378", one("SELECT PrevQuestId FROM quest_template WHERE Id=34824") == "34378"),
    ("G6", "36100 started by 77209 Baros Alexston", one("SELECT COUNT(*) FROM creature_queststarter WHERE id=77209 AND quest=36100") == "1"),
    ("G7", "Master Surveyor visible", one("SELECT phaseMask FROM gameobject WHERE guid=31142652") == "65535"),
    ("G7", "Master Surveyor script gated to Horde + 34378 in progress",
     "GetTeamId() != TEAM_HORDE" in FFR and "QUEST_ETABLISH_YOUR_GARRISON_H) != QUEST_STATUS_INCOMPLETE" in FFR),
    ("G8", "Garrison Ford only for players who reached their Establish quest",
     "static bool CanUseGarrisonFord" in NPC and NPC.count("CanUseGarrisonFord(p_Player)") >= 2),
    ("G8", "Ford Horde credit uses the GO objective type", "QuestObjectiveSatisfy(233664, 1, QUEST_OBJECTIVE_TYPE_GO)" in NPC),
    ("G9", "Eventide Landing no longer forces phase 4 on everyone",
     "|| QUEST_STATUS_COMPLETE)" not in SMV and "SetPhaseMask(p_Player->GetPhaseMask() | 4, true)" in SMV),
    ("G10", "Things Are Not Goren Our Way 35154 / 34192 require garrison level 2 (Mine plot)",
     one("SELECT COUNT(*) FROM conditions WHERE SourceTypeOrReferenceId=19 AND SourceEntry IN (35154,34192) "
         "AND ConditionTypeOrReference=40 AND ConditionValue1=2") == "2"),
    ("G10", "Gorsol / Timothy Leens offer the quest only when CanTakeQuest passes",
     all("if (p_Player->CanTakeQuest(l_Quest, false))" in f for f in (HMINE, AMINE))),
    ("G11", "Scrappin' 36662 / Battle Pet Roundup 36483 require garrison level 3 (Menagerie plot); Lio 85418 starts 36483",
     one("SELECT COUNT(*) FROM conditions WHERE SourceTypeOrReferenceId=19 AND SourceEntry IN (36662,36483) "
         "AND ConditionTypeOrReference=40 AND ConditionValue1=3") == "2"
     and one("SELECT COUNT(*) FROM creature_queststarter WHERE id=85418 AND quest=36483") == "1"),
    ("kept", "Alliance Baros gossip still gated by 34586 (already correct)",
     one("SELECT COUNT(*) FROM conditions WHERE SourceTypeOrReferenceId=15 AND SourceGroup=16871 AND ConditionTypeOrReference=9 AND ConditionValue1=34586") == "1"),
    ("kept", "33527 Last Steps still auto-complete (owner request 2026_09_13_04)",
     int(one("SELECT Flags FROM quest_template WHERE Id=33527")) & 0x100000 != 0),
]
ok = 0
for tag, text, res in checks:
    ok += bool(res)
    print(f"[{'PASS' if res else 'FAIL'}] {tag:10} {text}")
print(f"\n{ok}/{len(checks)} pass")
