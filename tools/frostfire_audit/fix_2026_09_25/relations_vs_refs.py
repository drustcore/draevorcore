"""Read-only: for the Frostfire quests that are not offered / not ended by a visible NPC or GO in live, list the
starters and enders the references (uwow, world) have, with spawn counts in live / uwow / world.
Usage (repo root): python tools/frostfire_audit/fix_2026_09_25/relations_vs_refs.py <mysql cnf>
"""
import collections, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
MYSQL = r"C:\Program Files\MySQL\MySQL Server 5.7\bin\mysql.exe"


def q(sql, db):
    out = subprocess.run([MYSQL, f"--defaults-extra-file={sys.argv[1]}", "--batch", "-N", db], input=sql.encode(), capture_output=True)
    if out.returncode:
        raise SystemExit(out.stderr.decode(errors="replace"))
    rows = [l[:-1] if l.endswith("\r") else l for l in out.stdout.decode("utf-8", errors="replace").split("\n")]
    return [l.split("\t") for l in rows if l]


# quests from the reachability report that miss a visible starter and/or ender (not hidden / bonus)
txt = open(os.path.join(HERE, "reachability_before.txt"), encoding="utf-8").read()
need = {}
reason = None
for line in txt.splitlines():
    m = re.match(r"  \[\d+\] (.*)", line)
    if m:
        reason = m.group(1); continue
    m = re.match(r"      (\d+) ", line)
    if m and reason and not reason.startswith("hidden") and not reason.startswith("bonus"):
        need[int(m.group(1))] = reason
ids = ",".join(map(str, sorted(need))) or "0"

title = {int(i): t for i, t in q(f"SELECT Id, Title FROM quest_template WHERE Id IN ({ids})", "draenorcore_world")}
DBS = ("draenorcore_world", "uwow", "world")
rel = {}
for db in DBS:
    for t in ("creature_queststarter", "creature_questender", "gameobject_queststarter", "gameobject_questender"):
        d = collections.defaultdict(set)
        for e, qu in q(f"SELECT id, quest FROM {t} WHERE quest IN ({ids})", db):
            d[int(qu)].add(int(e))
        rel[db, t] = d
ents_c = {e for (db, t), d in rel.items() if t.startswith("creature") for s in d.values() for e in s}
ents_g = {e for (db, t), d in rel.items() if t.startswith("gameobject") for s in d.values() for e in s}
spawn = {}
for db in DBS:
    spawn[db, "c"] = collections.Counter(int(e) for (e,) in q(f"SELECT id FROM creature WHERE id IN ({','.join(map(str, ents_c)) or 0})", db))
    spawn[db, "g"] = collections.Counter(int(e) for (e,) in q(f"SELECT id FROM gameobject WHERE id IN ({','.join(map(str, ents_g)) or 0})", db))
cname = {int(e): n for e, n in q(f"SELECT entry, name FROM creature_template WHERE entry IN ({','.join(map(str, ents_c)) or 0})", "draenorcore_world")}

for x in sorted(need):
    print(f"{x} {title.get(x, '?')[:50]}  [{need[x]}]")
    for t, k in (("creature_queststarter", "c"), ("gameobject_queststarter", "g"), ("creature_questender", "c"), ("gameobject_questender", "g")):
        allents = set().union(*(rel[db, t].get(x, set()) for db in DBS))
        for e in sorted(allents):
            inrel = "".join(("L" if e in rel["draenorcore_world", t].get(x, ()) else "-", "U" if e in rel["uwow", t].get(x, ()) else "-",
                             "W" if e in rel["world", t].get(x, ()) else "-"))
            sp = "/".join(str(spawn[db, k][e]) for db in DBS)
            print(f"    {t.split('_')[1][5:]:6} {k}{e:<7} {cname.get(e, '')[:26]:26} rel {inrel}  spawns L/U/W {sp}")
