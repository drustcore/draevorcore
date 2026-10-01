"""Read-only check: can every garrison quest objective actually be credited?

For each objective of the given quests it looks for a credit source matching the
objective TYPE, because this core only updates the matching type:
  KilledMonsterCredit -> type 0 (NPC)            (Player.cpp KilledMonsterCredit)
  TalkedToCreature    -> type 3 (NPC_INTERACT)   (NPCHandler.cpp gossip hello)
  QuestObjectiveSatisfy(id, n[, type = 0])       (Player.h default type 0)
Sources checked: spawned/killable creature, creature_template KillCredit1/2,
SmartAI action 33 (CALL_KILLEDMONSTER), SpellEffect.dbc effects 90/134 (KILL_CREDIT),
literal ID in C++ sources (scripts, game/Garrison, game/Handlers), spawned GO for type 2, gossip-capable spawned NPC for type 3.
Type 1 (item), 14 (criteria tree), 16/17 (currency) are reported but not judged.

Usage (repo root): python tools/garrison_audit/objective_credit_check.py <mysql cnf> <quest ids comma separated>
"""
import collections, glob, os, re, struct, subprocess, sys

MYSQL = r"C:\Program Files\MySQL\MySQL Server 5.7\bin\mysql.exe"
DBC = r"build/bin/RelWithDebInfo/data/dbc/SpellEffect.dbc"


def q(sql):
    out = subprocess.run([MYSQL, f"--defaults-extra-file={sys.argv[1]}", "--batch"], input=sql, capture_output=True, text=True)
    if out.returncode:
        raise SystemExit(out.stderr)
    lines = out.stdout.splitlines()
    hdr = lines[0].split("\t") if lines else []
    return [dict(zip(hdr, l.split("\t"))) for l in lines[1:]]


quests = sys.argv[2]
objs = q(f"SELECT o.ID,o.QuestID,o.Type,o.`Index`,o.ObjectID,o.Amount,REPLACE(IFNULL(o.Description,''),'\\t',' ') Description,q.Title "
         f"FROM quest_template_objective o JOIN quest_template q ON q.Id=o.QuestID WHERE o.QuestID IN ({quests}) ORDER BY o.QuestID,o.`Index`")
npc_ids = sorted({int(o["ObjectID"]) for o in objs if o["Type"] in ("0", "3") and int(o["ObjectID"]) > 0})
go_ids = sorted({int(o["ObjectID"]) for o in objs if o["Type"] == "2" and int(o["ObjectID"]) > 0})
inl = lambda s: ",".join(map(str, s)) or "NULL"

ct = {r["entry"]: r for r in q(f"SELECT entry,name,faction,npcflag,type,unit_flags,ScriptName,AIName FROM creature_template WHERE entry IN ({inl(npc_ids)})")}
cspawn = collections.Counter(r["id"] for r in q(f"SELECT id FROM creature WHERE id IN ({inl(npc_ids)})"))
killcredit = collections.defaultdict(list)
for r in q(f"SELECT entry,KillCredit1,KillCredit2 FROM creature_template WHERE KillCredit1 IN ({inl(npc_ids)}) OR KillCredit2 IN ({inl(npc_ids)})"):
    for k in ("KillCredit1", "KillCredit2"):
        if r[k] != "0":
            killcredit[r[k]].append(r["entry"])
smart33 = collections.defaultdict(list)
for r in q(f"SELECT entryorguid,source_type,action_param1 FROM smart_scripts WHERE action_type=33 AND action_param1 IN ({inl(npc_ids)})"):
    smart33[r["action_param1"]].append(f"{r['source_type']}:{r['entryorguid']}")
gt = {r["entry"]: r for r in q(f"SELECT entry,name,type,data1,ScriptName FROM gameobject_template WHERE entry IN ({inl(go_ids)})")}
gspawn = collections.Counter(r["id"] for r in q(f"SELECT id FROM gameobject WHERE id IN ({inl(go_ids)})"))

# SpellEffect.dbc: effect 90 / 134 (kill credit) MiscValue -> spell
spell_credit = collections.defaultdict(list)
b = open(DBC, "rb").read()
n, f, rs, _ = struct.unpack("<4I", b[4:20])
for i in range(n):
    v = struct.unpack_from("<%dI" % f, b, 20 + i * rs)
    if v[2] in (90, 134) and v[13] in npc_ids:
        spell_credit[str(v[13])].append(v[27])
cast_by = collections.defaultdict(list)
all_spells = sorted({s for l in spell_credit.values() for s in l})
if all_spells:
    for r in q(f"SELECT entryorguid,source_type,action_param1 FROM smart_scripts WHERE action_type IN (11,85,86,134) AND action_param1 IN ({inl(all_spells)})"):
        cast_by[r["action_param1"]].append(f"smart {r['source_type']}:{r['entryorguid']}")
    for r in q(f"SELECT entry,data10,data1 FROM gameobject_template WHERE type=10 AND data10 IN ({inl(all_spells)})"):
        cast_by[r["data10"]].append(f"GO {r['entry']}")
    for r in q(f"SELECT npc_entry,spell_id FROM npc_spellclick_spells WHERE spell_id IN ({inl(all_spells)})"):
        cast_by[r["spell_id"]].append(f"spellclick {r['npc_entry']}")

# literal IDs in C++ sources
lit = set()
for pat in ("src/server/scripts/**/*.cpp", "src/server/scripts/**/*.h", "src/server/scripts/**/*.hpp", "src/server/game/Garrison/**/*.*",
            "src/server/game/Handlers/*.cpp"):   # gossip / choice credits (MiscHandler, QuestHandler)
    for p in glob.glob(pat, recursive=True):
        lit.update(re.findall(r"\b\d{4,6}\b", open(p, encoding="utf-8", errors="replace").read()))

TYPES = {"0": "NPC", "1": "ITEM", "2": "GO", "3": "TALKTO", "14": "CRITERIA", "16": "HAVE_CURRENCY", "17": "OBTAIN_CURRENCY"}
bad = 0
for o in objs:
    t, oid = o["Type"], o["ObjectID"]
    src, verdict = [], ""
    if t == "0":
        c = ct.get(oid)
        if not c:
            verdict = "NO creature_template for NPC objective"
        else:
            # type 10 (not specified) is mostly kill-credit bunnies; it still counts when the
            # creature can be attacked: not friendly 35 and no NON_ATTACKABLE (0x2),
            # IMMUNE_TO_PC (0x100) or NOT_SELECTABLE (0x2000000) unit flag (e.g. Hydra Egg 85786)
            attackable = c["faction"] not in ("35",) and (c["type"] != "10" or not int(c["unit_flags"] or 0) & 0x2000102)
            if cspawn[oid] and attackable:
                src.append(f"kill {cspawn[oid]} spawn(s)")
            if killcredit[oid]: src.append(f"KillCredit of {killcredit[oid][:4]}")
            if smart33[oid]: src.append(f"SmartAI {smart33[oid][:3]}")
            for s in spell_credit[oid]:
                src.append(f"spell {s}" + (f" via {cast_by[str(s)][:2]}" if cast_by[str(s)] else ""))
            if oid in lit: src.append("C++ literal")
    elif t == "3":
        c = ct.get(oid)
        if not c:
            verdict = "NO creature_template for talk-to objective"
        else:
            if cspawn[oid]: src.append(f"gossip on {cspawn[oid]} spawn(s)")
            if oid in lit: src.append("C++ literal (script spawn/credit?)")
    elif t == "2":
        g = gt.get(oid)
        if not g:
            verdict = "NO gameobject_template"
        else:
            if gspawn[oid]: src.append(f"GO type {g['type']} {gspawn[oid]} spawn(s)")
            if g["ScriptName"]: src.append(f"script {g['ScriptName']}")
            if oid in lit: src.append("C++ literal")
    else:
        verdict = "(not judged)"
    if not verdict:
        verdict = "OK: " + "; ".join(src) if src else "NO CREDIT SOURCE FOUND"
    if verdict.startswith("NO"):
        bad += 1
    name = ct.get(oid, gt.get(oid, {})).get("name", "") if t in ("0", "2", "3") else ""
    print(f"{o['QuestID']:>6} {o['Title'][:28]:28} obj{o['ID']} idx{o['Index']} {TYPES.get(t, t):8} {oid:>7} x{o['Amount']:<4} {name[:24]:24} -> {verdict}")
print(f"\n{bad} objective(s) without any credit source")
