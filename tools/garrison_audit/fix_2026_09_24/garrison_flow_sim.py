"""Read-only garrison quest-flow simulator (Horde Frostwall / Alliance Lunarfall).

Engine rules replicated from this core (same as tools/tanaan_audit/fix_2026_09_23/quest_flow_sim.py):
race mask, positive ExclusiveGroup, prevQuests any-of with negative-group rule, conditions
SourceType 19 (MAPID only), not already taken/rewarded. NPC offers need a spawn the player
can see: same map and (spawn.phaseMask & player mask); garrison maps (1152/1153/1330,
1158/1159/1331) are treated as fully visible once the player owns a garrison.
Player phase on map 1116:
  Horde    - 1 (nothing grants other phases in Frostfire once the inert phase_definitions
             are gone; before the fix they reset the mask to 1 anyway).
  Alliance - playerScript_shadowmoon_phase_handler: 3 after 34575, 5 after 34582,
             13 after 34583, |16 after 34584, |32 after 34616 (complete or rewarded).
Garrison creation: Horde - Master Surveyor GO 233664 visible and 34378 incomplete (script
go_frostridge_master_surveyor, gated in this fix pass); Alliance - Baros 79243 gossip
(condition: 34586 taken) casts 161031 -> CREATE_GARRISON + credit 79757.
Usage (repo root): python tools/garrison_audit/fix_2026_09_24/garrison_flow_sim.py <mysql cnf>
"""
import collections, subprocess, sys

MYSQL = r"C:\Program Files\MySQL\MySQL Server 5.7\bin\mysql.exe"
HORDE_RACE, ALLY_RACE = 2, 1
H_GARR, A_GARR = {1152, 1153, 1330}, {1158, 1159, 1331}


def q(sql):
    out = subprocess.run([MYSQL, f"--defaults-extra-file={sys.argv[1]}", "--batch"], input=sql, capture_output=True, text=True)
    if out.returncode:
        raise SystemExit(out.stderr)
    lines = out.stdout.splitlines()
    hdr = lines[0].split("\t") if lines else []
    return [dict(zip(hdr, l.split("\t"))) for l in lines[1:]]


QUESTS = {int(r["Id"]): r for r in q(
    "SELECT Id,Title,RequiredRaces,PrevQuestId,NextQuestId,ExclusiveGroup,MinLevel FROM quest_template "
    "WHERE ZoneOrSort IN (6719,6720,-403,0) AND MinLevel BETWEEN 0 AND 100 OR Id IN (33868,34575,36100,37669,36706)")}
ids = ",".join(map(str, QUESTS))
STARTERS = collections.defaultdict(list)   # quest -> [(map, phaseMask)]
for r in q(f"SELECT s.quest,c.map,c.phaseMask FROM creature_queststarter s JOIN creature c ON c.id=s.id WHERE s.quest IN ({ids})"):
    STARTERS[int(r["quest"])].append((int(r["map"]), int(r["phaseMask"])))
for r in q(f"SELECT s.quest,g.map,g.phaseMask FROM gameobject_queststarter s JOIN gameobject g ON g.id=s.id WHERE s.quest IN ({ids})"):
    STARTERS[int(r["quest"])].append((int(r["map"]), int(r["phaseMask"])))
COND = collections.defaultdict(list)
for r in q(f"SELECT SourceEntry,ConditionValue1,NegativeCondition FROM conditions WHERE SourceTypeOrReferenceId=19 AND ConditionTypeOrReference=22 AND SourceEntry IN ({ids})"):
    COND[int(r["SourceEntry"])].append((int(r["ConditionValue1"]), r["NegativeCondition"] == "1"))
SPAWN = {k: [(int(r["map"]), int(r["phaseMask"])) for r in q(f"SELECT map,phaseMask FROM {t} WHERE id={e}")]
         for k, t, e in (("surveyor", "gameobject", 233664), ("trees", "gameobject", 230527), ("baros", "creature", 79243), ("slaves", "creature", 76238))}
OBJ = {int(r["QuestID"]) for r in q("SELECT DISTINCT QuestID FROM quest_template_objective WHERE QuestID IN (34375,33344)")}

PRE_FIX_RACES = [33344, 33408, 33410, 33526, 33815, 33816, 34364, 34375, 34378, 34379, 34402, 34461, 34462, 34592, 34736, 34765,
                 34775, 34822, 34824, 34844, 34861, 36079, 36274, 36345, 36346, 36567, 36592, 36614, 36615, 36706, 37014, 37060,
                 38351, 38354, 38427]


class World:
    def __init__(self, pre):
        self.q = {k: dict(v) for k, v in QUESTS.items()}
        self.st = {k: list(v) for k, v in STARTERS.items()}
        self.spawn = {k: list(v) for k, v in SPAWN.items()}
        self.obj = set(OBJ)
        if pre:   # values from tools/garrison_audit/fix_2026_09_24/db_backup
            for i in PRE_FIX_RACES:
                if i in self.q: self.q[i]["RequiredRaces"] = "0"
            self.q[34824]["PrevQuestId"] = "0"; self.q[36592]["MinLevel"] = "92"; self.q[36615]["MinLevel"] = "92"
            self.st[36100] = []
            self.spawn["trees"] = [(m, 2 if p == 65535 else p) for m, p in self.spawn["trees"]]
            self.spawn["surveyor"] = [(m, 2) for m, _ in self.spawn["surveyor"]]
            self.obj = set()
        self.prev = collections.defaultdict(list); self.groups = collections.defaultdict(list)
        for i, r in self.q.items():
            p, n, e = int(r["PrevQuestId"]), int(r["NextQuestId"]), int(r["ExclusiveGroup"])
            if p: self.prev[i].append(p)
            if n: self.prev[abs(n)].append(-i if n < 0 else i)
            if e: self.groups[e].append(i)


class P:
    def __init__(self, w, race, level=90):
        self.w, self.race, self.level = w, race, level
        self.rew, self.log, self.garrison = set(), set(), False

    def none(self, x): return x not in self.rew and x not in self.log

    def mask(self):
        if self.race == HORDE_RACE:
            return 1
        m = 1
        done = lambda x: x in self.rew or x in self.log_complete
        if done(34575): m = 3
        if done(34582): m = 5
        if done(34583): m = 13
        if done(34584): m |= 16
        if done(34616): m |= 32
        return m

    log_complete = property(lambda self: set())   # objectives are assumed creditable (checked separately)

    def maps(self):
        g = (H_GARR if self.race == HORDE_RACE else A_GARR) if self.garrison else set()
        return {1116} | g

    def sees(self, spawns):
        m = self.mask()
        return any(mp in self.maps() and (mp != 1116 or pm & m) for mp, pm in spawns)

    def can_take(self, x):
        w, r = self.w, self.w.q.get(x)
        if r is None or not self.none(x) or int(r["MinLevel"]) > self.level: return False
        races = int(r["RequiredRaces"])
        if races and races not in (67108863,) and not races & self.race: return False
        ex = int(r["ExclusiveGroup"])
        if ex > 0 and any(o != x and not self.none(o) for o in w.groups[ex]): return False
        for mp, neg in COND.get(x, []):
            if (mp in self.maps()) == neg: return False
        prevs = w.prev.get(x, [])
        if not prevs: return True
        for p in prevs:
            pr = w.q.get(abs(p))
            if pr is None: continue
            pe = int(pr["ExclusiveGroup"])
            if p > 0 and abs(p) in self.rew and (pe >= 0 or all(o in self.rew for o in w.groups[pe] if o != abs(p))): return True
            if p < 0 and not self.none(abs(p)) and (pe >= 0 or all(not self.none(o) for o in w.groups[pe] if o != abs(p))): return True
        return False

    def offered(self, x):
        return self.sees(self.w.st.get(x, [])) and self.can_take(x)


def walk(w, race, goal):
    p = P(w, race); p.log.add(33868 if race == HORDE_RACE else 34575); order = []; blocked = []
    for _ in range(80):
        prog = False
        est = 34378 if race == HORDE_RACE else 34586
        if est in p.log and not p.garrison:
            if race == HORDE_RACE and p.sees(w.spawn["surveyor"]): p.garrison = True
            if race == ALLY_RACE and p.sees(w.spawn["baros"]): p.garrison = True
            if not p.garrison: blocked.append(f"{est}: no visible way to create the garrison")
        for x in sorted(p.log):
            if x == est and not p.garrison: continue
            if x == 34375 and 34375 in w.obj and sum(1 for mp, pm in w.spawn["trees"] if mp == 1116 and pm & p.mask()) < 6:
                blocked.append("34375: fewer than 6 visible Tree Markings"); continue
            p.log.discard(x); p.rew.add(x); order.append(x); prog = True
        for x in sorted(w.q):
            if x not in (33868, 34575) and p.offered(x):
                p.log.add(x); prog = True
        if goal in p.rew or not prog: break
    return order, goal in p.rew, sorted(set(blocked))


def check(name, ok):
    print(f"  [{'PASS' if ok else 'FAIL'}] {name}")
    return ok


res = []
for label, pre in (("PRE-FIX (backup values)", True), ("LIVE (after fix)", False)):
    w = World(pre); print(f"\n=== {label}")
    for fname, race, goal in (("Horde", HORDE_RACE, 36567), ("Alliance", ALLY_RACE, 36592)):
        order, ok, blocked = walk(w, race, goal)
        print(f"  {fname}: reaches 'Bigger is Better' ({goal}): {ok}; steps {len(order)}; blocked: {blocked or 'none'}")
        print(f"    {' > '.join(map(str, order[:40]))}")
    a_at_frostwall = P(w, ALLY_RACE); a_at_frostwall.rew |= {34575, 34582, 34583}
    h_at_lunarfall = P(w, HORDE_RACE); h_at_lunarfall.rew |= {33868, 33815, 34402, 34364}
    horde_only = {x for x in PRE_FIX_RACES if x in w.q and x not in (36079, 36274, 36592, 36615, 38354)}
    ally_only = {36079, 36274, 36592, 36615, 38354}
    early = P(w, HORDE_RACE); early.rew |= {33868, 33815, 34402, 34364, 34375, 34592, 34765}
    ally_g = P(w, ALLY_RACE); ally_g.rew |= {34575, 34582, 34583, 34584, 34616, 34585, 34586}; ally_g.garrison = True
    horde = P(w, HORDE_RACE)
    res.append((label, [
        check("Alliance cannot take any Horde-only garrison quest offered on map 1116", not [x for x in horde_only if a_at_frostwall.offered(x)]),
        check("Horde cannot take any Alliance-only garrison quest offered on map 1116", not [x for x in ally_only if h_at_lunarfall.offered(x)]),
        check("'What We Got' (34824) not available before Establish Your Garrison", not early.can_take(34824)),
        check("Alliance 'Building for Professions' (36100) obtainable in the garrison", ally_g.offered(36100)),
        check("'Back to Work' (34375) has its objective and >= 6 visible Tree Markings",
              34375 in w.obj and sum(1 for mp, pm in w.spawn["trees"] if mp == 1116 and pm & 1) >= 6),
        check("'Armed and Dangerous' (33344) has its objective", 33344 in w.obj),
        check("Horde Master Surveyor visible (phase 1)", horde.sees(w.spawn["surveyor"])),
        check("Alliance 'My Very Own Castle' needs level 100 like the Horde one", int(w.q[36615]["MinLevel"]) == int(w.q[36614]["MinLevel"]) == 100),
    ]))
print("\nSUMMARY")
for label, oks in res:
    print(f"  {label}: {sum(oks)}/{len(oks)} checks pass")
