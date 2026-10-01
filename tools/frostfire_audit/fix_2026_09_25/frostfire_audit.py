"""Read-only Frostfire Ridge quest audit (2026-09-25).

Scope: every quest whose ZoneOrSort is Frostfire Ridge (6720) or one of its subzones (AreaTable parent chain,
garrison areas 7004/7096/7103/7104/7210 excluded - garrison pass), plus quests with ZoneOrSort <= 0 whose
starter or ender is spawned in one of those areas on map 1116.

Checks (objective credit for types 0/2/3 is done by tools/garrison_audit/objective_credit_check.py):
  S  starter : creature/GO starter listed and spawned
  E  ender   : creature/GO ender listed and spawned (not needed for AUTO_REWARDED 0x400)
  I  items   : type-1 objective items - loot sources (creature via lootid, GO via chest/goober loot id), source spawned,
               live chance vs uwow and the LegionCore dump
  Z  ground  : every spawn of a starter / ender / objective NPC / GO / loot source in Frostfire: Z against the
               server's .map terrain and .mmtile navmesh (under the terrain with no walkable layer near Z = buried)
Usage (repo root): python tools/frostfire_audit/fix_2026_09_25/frostfire_audit.py <mysql cnf>
"""
import collections, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from terrain_height import height          # noqa: E402
from navmesh_height import heights as nav  # noqa: E402

MYSQL = r"C:\Program Files\MySQL\MySQL Server 5.7\bin\mysql.exe"
DUMP = "LegionCore_world_2020_04_25.sql"


def q(sql, db="draenorcore_world"):
    out = subprocess.run([MYSQL, f"--defaults-extra-file={sys.argv[1]}", "--batch", db], input=sql.encode(), capture_output=True)
    if out.returncode:
        raise SystemExit(out.stderr.decode(errors="replace"))
    # bytes + split on \n only: text mode turns a bare \r inside a name into a line break
    lines = [l[:-1] if l.endswith("\r") else l for l in out.stdout.decode("utf-8", errors="replace").split("\n")]
    lines = [l for l in lines if l]
    hdr = lines[0].split("\t") if lines else []
    return [dict(zip(hdr, l.split("\t"))) for l in lines[1:]]


inl = lambda s: ",".join(map(str, sorted(s))) or "NULL"
AREAS = {int(a) for a in open(os.path.join(HERE, "frostfire_area_ids.txt")).read().strip().split(",")}

# ---------------------------------------------------------------- spawns on map 1116 in Frostfire areas
cre = q("SELECT guid,id,areaId,position_x x,position_y y,position_z z,phaseMask,PhaseID,PhaseGroupID FROM creature WHERE map=1116 AND zoneId=6720")
gob = q("SELECT guid,id,areaId,position_x x,position_y y,position_z z,phaseMask,PhaseID,PhaseGroupID FROM gameobject WHERE map=1116 AND zoneId=6720")
cre = [r for r in cre if int(r["areaId"]) in AREAS]
gob = [r for r in gob if int(r["areaId"]) in AREAS]
ff_c = {int(r["id"]) for r in cre}
ff_g = {int(r["id"]) for r in gob}

cs = q("SELECT id,quest FROM creature_queststarter"); ce = q("SELECT id,quest FROM creature_questender")
gs = q("SELECT id,quest FROM gameobject_queststarter"); ge = q("SELECT id,quest FROM gameobject_questender")
qt = {int(r["Id"]): r for r in q("SELECT Id,Title,ZoneOrSort,Flags,SpecialFlags,Method,RequiredRaces,SourceItemId,SourceSpellId,PrevQuestId,NextQuestIdChain FROM quest_template")}

quests = {i for i, r in qt.items() if int(r["ZoneOrSort"]) in AREAS}
for rows, ids in ((cs, ff_c), (ce, ff_c), (gs, ff_g), (ge, ff_g)):
    for r in rows:
        qid = int(r["quest"])
        if int(r["id"]) in ids and qid in qt and int(qt[qid]["ZoneOrSort"]) <= 0:
            quests.add(qid)
open(os.path.join(HERE, "frostfire_quest_ids.txt"), "w").write(inl(quests))

starters = collections.defaultdict(list); enders = collections.defaultdict(list)
for rows, dst, kind in ((cs, starters, "c"), (gs, starters, "g"), (ce, enders, "c"), (ge, enders, "g")):
    for r in rows:
        if int(r["quest"]) in quests:
            dst[int(r["quest"])].append((kind, int(r["id"])))

objs = q(f"SELECT ID,QuestID,Type,`Index`,ObjectID,Amount FROM quest_template_objective WHERE QuestID IN ({inl(quests)})")

npcs = {i for l in list(starters.values()) + list(enders.values()) for k, i in l if k == "c"}
gos = {i for l in list(starters.values()) + list(enders.values()) for k, i in l if k == "g"}
npcs |= {int(o["ObjectID"]) for o in objs if o["Type"] in ("0", "3")}
gos |= {int(o["ObjectID"]) for o in objs if o["Type"] == "2"}
items = {int(o["ObjectID"]) for o in objs if o["Type"] == "1"}

# ---------------------------------------------------------------- item sources
ctl = q("SELECT entry,name,lootid,faction FROM creature_template")
lootid_of = {int(r["entry"]): int(r["lootid"]) for r in ctl}
cname = {int(r["entry"]): r["name"] for r in ctl}
by_lootid = collections.defaultdict(list)
for e, l in lootid_of.items():
    if l:
        by_lootid[l].append(e)
gtl = q("SELECT entry,type,name,data0,data1 FROM gameobject_template")
gname = {int(r["entry"]): r["name"] for r in gtl}
go_loot = collections.defaultdict(list)          # loot id -> GO entries (chest type 3: data1; goober type 10: data1 is questId - skip)
for r in gtl:
    if r["type"] == "3" and r["data1"] not in ("0", ""):
        go_loot[int(r["data1"])].append(int(r["entry"]))
cl = q(f"SELECT entry,item,ChanceOrQuestChance c FROM creature_loot_template WHERE item IN ({inl(items)})")
gl = q(f"SELECT entry,item,ChanceOrQuestChance c FROM gameobject_loot_template WHERE item IN ({inl(items)})")
il = q(f"SELECT entry,item,ChanceOrQuestChance c FROM item_loot_template WHERE item IN ({inl(items)})")
ucl = q(f"SELECT entry,item,ChanceOrQuestChance c FROM creature_loot_template WHERE item IN ({inl(items)})", "uwow")
ugl = q(f"SELECT entry,item,ChanceOrQuestChance c FROM gameobject_loot_template WHERE item IN ({inl(items)})", "uwow")

dump = {"creature_loot_template": {}, "gameobject_loot_template": {}}
itemre = "|".join(map(str, sorted(items))) or "0"
rowre = re.compile(r"\((\d+),(%s),(-?[\d.]+)," % itemre)
cur = None                                   # SQLyog: "insert  into `t`(...) values" then one "(...)," row per line
with open(DUMP, encoding="utf-8", errors="replace") as f:
    for line in f:
        if line.startswith("insert  into `"):
            t = line[len("insert  into `"):line.index("`", len("insert  into `"))]
            cur = t if t in dump else None
        if cur:
            for m in rowre.finditer(line):
                dump[cur][(int(m.group(1)), int(m.group(2)))] = float(m.group(3))
            if line.rstrip().endswith(";"):
                cur = None

cspawn_all = collections.Counter(int(r["id"]) for r in q(f"SELECT id FROM creature WHERE id IN "
                                                         f"({inl(npcs | set(e for l in by_lootid.values() for e in l) | {int(x['entry']) for x in ucl})})"))
gspawn_all = collections.Counter(int(r["id"]) for r in q(f"SELECT id FROM gameobject WHERE id IN ({inl(gos | set(e for l in go_loot.values() for e in l))})"))
spell_items = set()
for r in q(f"SELECT entryorguid,action_param1 FROM smart_scripts WHERE action_type=56 AND action_param1 IN ({inl(items)})"):
    spell_items.add(int(r["action_param1"]))

# spells creating the item: SpellEffect.dbc effect 24 CREATE_ITEM / 157 CREATE_ITEM_2, EffectItemType = field 11, SpellID = 27
import struct  # noqa: E402
_b = open("build/bin/RelWithDebInfo/data/dbc/SpellEffect.dbc", "rb").read()
_n, _f, _rs, _ = struct.unpack_from("<4I", _b, 4)
create = collections.defaultdict(set)
for _i in range(_n):
    _v = struct.unpack_from("<%dI" % _f, _b, 20 + _i * _rs)
    if _v[2] in (24, 157) and _v[11] in items:
        create[_v[11]].add(_v[27])
allsp = {s for ss in create.values() for s in ss}
casters = collections.defaultdict(list)
if allsp:
    for r in q(f"SELECT entryorguid,source_type,action_param1 FROM smart_scripts WHERE action_type IN (11,85,86,134) AND action_param1 IN ({inl(allsp)})"):
        casters[int(r["action_param1"])].append(f"smart {r['source_type']}:{r['entryorguid']}")
    for r in q(f"SELECT entry,type,data0,data10 FROM gameobject_template WHERE (type=10 AND data10 IN ({inl(allsp)})) OR (type=22 AND data0 IN ({inl(allsp)}))"):
        casters[int(r["data10"] if r["type"] == "10" else r["data0"])].append(f"GO {r['entry']}")
    for r in q(f"SELECT entry,spellid_1,spellid_2 FROM item_template WHERE spellid_1 IN ({inl(allsp)}) OR spellid_2 IN ({inl(allsp)})"):
        for k in ("spellid_1", "spellid_2"):
            if int(r[k]) in allsp:
                casters[int(r[k])].append(f"item {r['entry']}")
    for r in q(f"SELECT npc_entry,spell_id FROM npc_spellclick_spells WHERE spell_id IN ({inl(allsp)})"):
        casters[int(r["spell_id"])].append(f"spellclick {r['npc_entry']}")
lit = set()
import glob  # noqa: E402
for _p in glob.glob("src/server/scripts/**/*.cpp", recursive=True) + glob.glob("src/server/scripts/**/*.h", recursive=True):
    lit.update(int(x) for x in re.findall(r"\b\d{5,6}\b", open(_p, encoding="utf-8", errors="replace").read()))

# reachability (frostfire_reachability.py output, after the fix when present): quests not listed there are offered and ended by a visible NPC/GO
reach = {}
_reason = None
_rf = os.path.join(HERE, "reachability_after.txt")
if not os.path.exists(_rf):
    _rf = os.path.join(HERE, "reachability_before.txt")
for _l in open(_rf, encoding="utf-8").read().splitlines():
    _m = re.match(r"  \[\d+\] (.*)", _l)
    if _m:
        _reason = _m.group(1); continue
    _m = re.match(r"      (\d+) ", _l)
    if _m and _reason:
        reach[int(_m.group(1))] = _reason

out = []
def P(*a):
    out.append(" ".join(str(x) for x in a))

# ---------------------------------------------------------------- S / E
P(f"# Frostfire Ridge quest audit - {len(quests)} quests, {len(objs)} objectives\n")
P("## S/E - starters and enders")
for qid in sorted(quests):
    r = qt[qid]; fl = int(r["Flags"])
    st, en = starters.get(qid, []), enders.get(qid, [])
    msgs = []
    if not st and not (fl & 0x80000 or fl & 0x200000 or int(r["SpecialFlags"]) & 4 or r["SourceItemId"] != "0" or r["SourceSpellId"] != "0"):
        msgs.append("S: no creature/GO starter (item/script/auto?)")
    for k, i in st:
        if not (cspawn_all if k == "c" else gspawn_all)[i]:
            msgs.append(f"S: starter {k}{i} {(cname if k == 'c' else gname).get(i, '?')} has NO spawn")
    if not en and not fl & 0x400:
        msgs.append("E: no ender")
    for k, i in en:
        n = (cspawn_all if k == "c" else gspawn_all)[i]
        if not n:
            msgs.append(f"E: ender {k}{i} {(cname if k == 'c' else gname).get(i, '?')} has NO spawn")
    for m in msgs:
        P(f"{qid:>6} {r['Title'][:40]:40} {m}")

# ---------------------------------------------------------------- I
P("\n## I - item objectives (live chance | uwow | LegionCore dump)")
for o in sorted(objs, key=lambda o: (int(o["QuestID"]), int(o["Index"]))):
    if o["Type"] != "1":
        continue
    qid, it = int(o["QuestID"]), int(o["ObjectID"])
    srcs = []
    for r in cl:
        if int(r["item"]) == it:
            le = int(r["entry"])
            for e in by_lootid.get(le, []) or [None]:
                if e is None:
                    srcs.append(f"creature-loot {le} (no creature uses this lootid)"); continue
                u = next((x["c"] for x in ucl if int(x["entry"]) == e and int(x["item"]) == it), "-")
                d = dump["creature_loot_template"].get((e, it), "-")
                bad = ""
                ref = [float(v) for v in (u, d) if v != "-"]
                if not cspawn_all[e]:
                    bad = "  <-- NOT SPAWNED"
                elif ref and abs(float(r["c"])) < 0.5 * min(abs(v) for v in ref):
                    bad = "  <-- LOW vs references"
                srcs.append(f"npc {e} {cname.get(e, '?')[:22]} ({cspawn_all[e]} sp) {r['c']} | {u} | {d}{bad}")
    for r in gl:
        if int(r["item"]) == it:
            le = int(r["entry"])
            u = next((x["c"] for x in ugl if int(x["entry"]) == le and int(x["item"]) == it), "-")
            d = dump["gameobject_loot_template"].get((le, it), "-")
            ents = go_loot.get(le, [])
            n = sum(gspawn_all[e] for e in ents)
            srcs.append(f"go-loot {le} GO {ents[:3]} ({n} sp) {r['c']} | {u} | {d}" + ("  <-- NO GO SPAWNED" if not n else ""))
    for r in il:
        if int(r["item"]) == it:
            srcs.append(f"item-loot container {r['entry']} {r['c']}")
    if it in spell_items:
        srcs.append("SmartAI add-item")
    for sp in sorted(create.get(it, ())):
        srcs.append(f"spell {sp} creates it, cast by {casters[sp][:4] or ('C++ literal' if sp in lit else 'NOTHING FOUND')}")
    # reference-only sources (in uwow but not in live)
    for x in ucl:
        if int(x["item"]) == it and not any(int(r["entry"]) == lootid_of.get(int(x["entry"]), -1) and int(r["item"]) == it for r in cl):
            e = int(x["entry"])
            srcs.append(f"MISSING IN LIVE: uwow npc {e} {cname.get(e, '?')[:22]} ({cspawn_all.get(e, 0)} sp) {x['c']} | dump {dump['creature_loot_template'].get((e, it), '-')}  <-- MISSING")
    P(f"{qid:>6} {qt[qid]['Title'][:34]:34} item {it} x{o['Amount']}: [{reach.get(qid, 'offered+ended')}] " + ("NO SOURCE  <-- " if not srcs else ""))
    for s in srcs:
        P("        " + s)

# ---------------------------------------------------------------- Z
P("\n## Z - quest-related spawns in Frostfire that are under the ground (no walkable layer within 3 yd of Z)")
lootnpcs = {e for r in cl for e in by_lootid.get(int(r["entry"]), [])}
lootgos = {e for r in gl for e in go_loot.get(int(r["entry"]), [])}
for kind, rows, ids in (("creature", cre, npcs | lootnpcs), ("gameobject", gob, gos | lootgos)):
    for r in rows:
        e = int(r["id"])
        if e not in ids:
            continue
        x, y, z = float(r["x"]), float(r["y"]), float(r["z"])
        try:
            t = height(1116, x, y)
            if z >= t - 2.0:
                continue
            layers = [h for h, a, f in nav(1116, x, y)]
        except (OSError, AssertionError):
            continue
        if not [h for h in layers if abs(h - z) <= 3.0]:
            nm = cname.get(e) if kind == "creature" else gname.get(e)
            P(f"{kind:10} guid {r['guid']:>10} {e:>7} {str(nm)[:26]:26} z={z:8.2f} terrain={t:8.2f} navmesh={layers}")

open(os.path.join(HERE, "frostfire_audit_result.txt"), "w", encoding="utf-8").write("\n".join(out) + "\n")
print(len(out), "lines -> frostfire_audit_result.txt")
