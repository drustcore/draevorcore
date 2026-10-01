"""Read-only re-audit of every item handled by the 2026-09-23 Tanaan fix pass.
Usage: python reaudit_fix_items.py <mysql defaults-extra-file>   (run from repo root)"""
import re, subprocess, sys

MYSQL = r"C:\Program Files\MySQL\MySQL Server 5.7\bin\mysql.exe"


def q(sql):
    out = subprocess.run([MYSQL, f"--defaults-extra-file={sys.argv[1]}", "--batch", "-N"], input=sql, capture_output=True, text=True)
    if out.returncode:
        raise SystemExit(out.stderr)
    return [l.split("\t") for l in out.stdout.splitlines()]


def src(path):
    return open(path, encoding="utf-8", errors="replace").read()


TJ = src(r"src/server/scripts/Draenor/TanaanIntro/tanaan_jungle.cpp")
TH = src(r"src/server/scripts/Draenor/TanaanIntro/tanaan_jungle.h")
BL = src(r"src/server/scripts/EasternKingdoms/blasted_lands.cpp")
PL = src(r"src/server/game/Entities/Player/Player.cpp")
qt = {r[0]: r[1:] for r in q("SELECT Id,Title,Method,Flags,PrevQuestId,NextQuestId,ExclusiveGroup,NextQuestIdChain,MinLevel,RequiredRaces "
                              "FROM quest_template WHERE Id IN (34393,34420,34398,34423,34422,35240,34421,35241,35242,36881,7490,7495)")}
F = dict(Title=0, Method=1, Flags=2, Prev=3, Next=4, Excl=5, Chain=6, MinLevel=7, Races=8)
g = lambda i, f: qt[str(i)][F[f]]
starters = {tuple(r) for r in q("SELECT id,quest FROM creature_queststarter WHERE id=78558")}
cond = {tuple(r) for r in q("SELECT SourceTypeOrReferenceId,SourceEntry,ConditionValue1,NegativeCondition FROM conditions "
                            "WHERE SourceTypeOrReferenceId IN (19,20) AND ConditionTypeOrReference=22")}
ct = {r[0]: r[1] for r in q("SELECT entry,ScriptName FROM creature_template WHERE entry IN (78553,12922,42874)")}

checks = [
    ("BUG-1 (partial)", "Player.cpp only auto-adds 36881 when it is the WoD intro quest (QuestSort -402)",
     "GetZoneOrSort() == -402" in PL),
    ("BUG-1 (partial)", "36881 not acceptable / no mark on map 1265",
     {("19", "36881", "1265", "1"), ("20", "36881", "1265", "1")} <= cond),
    ("BUG-1 (partial)", "35933/34392/34393/34420 only on map 1265",
     all({("19", x, "1265", "0"), ("20", x, "1265", "0")} <= cond for x in ("35933", "34392", "34393", "34420"))),
    ("BUG-1 (kept, by rule)", "36881 BWL row, its relations and 7490/7495 left untouched",
     g(36881, "Title") == "Blackwing Lair Attunement" and ("78558", "36881") in starters and g(7490, "Prev") == "36881"),
    ("BUG-2", "34393 Method 2, no AUTOCOMPLETE flag", g(34393, "Method") == "2" and not int(g(34393, "Flags")) & 0x100000),
    ("BUG-2", "34420 Method 2", g(34420, "Method") == "2"),
    ("BUG-3", "34398 Prev 0, MinLevel 90, title 'The Dark Portal'",
     g(34398, "Prev") == "0" and g(34398, "MinLevel") == "90" and g(34398, "Title") == "The Dark Portal"),
    ("BUG-4", "78558 no longer starts 33868/34575", not ({("78558", "33868"), ("78558", "34575")} & starters)),
    ("BUG-4", "script still grants 33868/34575 after The Home Stretch", "GetQuestTemplate(34575)" in TJ and "GetQuestTemplate(33868)" in TJ),
    ("BUG-5", "34423 all races, 34422/35240 no negative exclusive group",
     g(34423, "Races") == "67108863" and g(34422, "Excl") == "0" and g(35240, "Excl") == "0"),
    ("BUG-6", "78553 ScriptName cleared", ct["78553"] == ""),
    ("BUG-7 (not changed)", "785560/827810 still in header - no verified ID exists", "785560" in TH and "827810" in TH),
    ("MUHTEMEL-1", "duplicate go_platform_tanaan registration removed", "\tnew go_platform_tanaan_destroyed();" not in TJ and "    new go_platform_tanaan_destroyed();" not in TJ),
    ("MUHTEMEL-2", "SetCastOnTeron inside the quest check",
     re.search(r"Talk\(0\);\s*\n\s*l_Player->SetCastOnTeron\(true\);", TJ) is not None),
    ("MUHTEMEL-3", "12922/42874 no longer bound to npc_generic_tanaan_guardian", ct["12922"] == "" and ct["42874"] == ""),
    ("MUHTEMEL-4", "blasted_lands.cpp no longer checks 36881", "36881) ==" not in BL and "36881) !=" not in BL),
    ("MUHTEMEL-5", "Home Stretch condition has correct precedence",
     "p_Player && p_Quest && (p_Quest->GetQuestId() == TanaanQuests::QuestTheHomeStretchAlly ||" in TJ),
    ("REGRESSION (proposal 0007)", "35241 Horde (Ashka->Thrall), 35242 Alliance (Rephuura->Maraad)",
     g(35241, "Races") == "33555378" and g(35242, "Races") == "18875469"),
    ("REGRESSION (proposal 0007)", "enum names match the data",
     "QuestVengeanceForTheFallenHorde      = 35241" in TH and "QuestVengeanceForTheFallenAlly       = 35242" in TH),
    ("NEW (sim)", "34421/35241/35240 do not unlock main-chain quests",
     all(g(i, "Next") == "0" and g(i, "Chain") == "0" for i in (34421, 35241, 35240))),
]
ok = 0
for tag, text, res in checks:
    ok += bool(res)
    print(f"[{'PASS' if res else 'FAIL'}] {tag:28} {text}")
print(f"\n{ok}/{len(checks)} pass")
