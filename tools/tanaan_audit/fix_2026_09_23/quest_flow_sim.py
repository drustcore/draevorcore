"""Read-only Tanaan Intro quest-flow simulator.

Replays this core's quest-availability rules against draenorcore_world:
  * Player::CanTakeQuest subset: SatisfyQuestRace, SatisfyQuestExclusiveGroup,
    SatisfyQuestPreviousQuest (Player.cpp:19951, any-of / negative-group rule),
    SatisfyQuestConditions (conditions SourceType 19, CONDITION_MAPID only),
    SatisfyQuestStatus (not already taken/rewarded).
  * prevQuests built like ObjectMgr::LoadQuests (ObjectMgr.cpp:4611-4629).
  * Script grants from tanaan_jungle.cpp (AddQuest ignores prerequisites).
Walks a Horde and an Alliance character from login to the Draenor hand-off
quest, once with the live DB and once with the pre-fix values overlaid, and
runs a few targeted assertions.

Usage: python quest_flow_sim.py <mysql defaults-extra-file>
"""
import subprocess, sys, collections

MYSQL = r"C:\Program Files\MySQL\MySQL Server 5.7\bin\mysql.exe"
CNF = sys.argv[1]
TANAAN_MAP = 1265
HORDE_ORC, ALLY_HUMAN = 2, 1          # race masks (orc, human)
HORDE_EXIT, ALLY_EXIT = 33868, 34575


def q(sql):
    out = subprocess.run([MYSQL, f"--defaults-extra-file={CNF}", "--batch"], input=sql, capture_output=True, text=True)
    if out.returncode:
        raise SystemExit(out.stderr)
    lines = out.stdout.splitlines()
    hdr = lines[0].split("\t") if lines else []
    return [dict(zip(hdr, l.split("\t"))) for l in lines[1:]]


QUESTS = {int(r["Id"]): r for r in q(
    "SELECT Id,Title,RequiredRaces,PrevQuestId,NextQuestId,ExclusiveGroup,Method,Flags FROM quest_template "
    "WHERE ZoneOrSort IN (-402,7025) OR Id IN (33868,34575,36881,7490,7495,35500)")}
STARTERS = collections.defaultdict(set)
for r in q("SELECT s.id,s.quest,(SELECT GROUP_CONCAT(DISTINCT c.map) FROM creature c WHERE c.id=s.id) maps "
           "FROM creature_queststarter s WHERE s.quest IN (" + ",".join(map(str, QUESTS)) + ")"):
    for m in (r["maps"] or "").split(","):
        if m and m != "NULL":
            STARTERS[int(r["quest"])].add((int(r["id"]), int(m)))
for r in q("SELECT s.id,s.quest,(SELECT GROUP_CONCAT(DISTINCT g.map) FROM gameobject g WHERE g.id=s.id) maps "
           "FROM gameobject_queststarter s WHERE s.quest IN (" + ",".join(map(str, QUESTS)) + ")"):
    for m in (r["maps"] or "").split(","):
        if m and m != "NULL":
            STARTERS[int(r["quest"])].add((-int(r["id"]), int(m)))
COND = collections.defaultdict(list)
for r in q("SELECT SourceEntry,ConditionValue1,NegativeCondition FROM conditions WHERE SourceTypeOrReferenceId=19 "
           "AND ConditionTypeOrReference=22 AND SourceEntry IN (" + ",".join(map(str, QUESTS)) + ")"):
    COND[int(r["SourceEntry"])].append((int(r["ConditionValue1"]), r["NegativeCondition"] == "1"))

# pre-fix values (tools/tanaan_audit/fix_2026_09_23/db_backup)
PRE_FIX = {
    34393: {"Method": "0", "Flags": "3145736"}, 34420: {"Method": "0"},
    34398: {"PrevQuestId": "35500"}, 34423: {"RequiredRaces": "18875469"},
    34422: {"ExclusiveGroup": "-34422"}, 35240: {"ExclusiveGroup": "-34422"},
    # state left by proposal 0007 (applied 21:55 from another session, reverted by 2026_09_23_08)
    35241: {"RequiredRaces": "18875469", "NextQuestId": "35005", "ExclusiveGroup": "-35241"},
    35242: {"RequiredRaces": "33555378"},
    34421: {"NextQuestId": "35005", "ExclusiveGroup": "-35241"},
}
PRE_FIX[35240]["NextQuestId"] = "34423"
PRE_FIX_STARTERS = {33868: {(78558, 1265), (78558, 1)}, 34575: {(78558, 1265), (78558, 1)}}


class World:
    def __init__(self, pre_fix):
        self.q = {k: dict(v) for k, v in QUESTS.items()}
        self.starters = {k: set(v) for k, v in STARTERS.items()}
        self.cond = {} if pre_fix else COND
        if pre_fix:
            for k, v in PRE_FIX.items():
                self.q[k].update(v)
            for k, v in PRE_FIX_STARTERS.items():
                self.starters.setdefault(k, set()).update(v)
        self.prev = collections.defaultdict(list)
        self.groups = collections.defaultdict(list)
        for i, r in self.q.items():
            p, n, e = int(r["PrevQuestId"]), int(r["NextQuestId"]), int(r["ExclusiveGroup"])
            if p:
                self.prev[i].append(p)
            if n:
                self.prev[abs(n)].append(-i if n < 0 else i)
            if e:
                self.groups[e].append(i)

    def autocomplete(self, qid):
        r = self.q[qid]
        return r["Method"] == "0" or int(r["Flags"]) & 0x100000


class Player:
    def __init__(self, world, race):
        self.w, self.race, self.rewarded, self.log, self.map = world, race, set(), set(), TANAAN_MAP

    def status_none(self, qid):
        return qid not in self.rewarded and qid not in self.log

    def can_take(self, qid):
        w, r = self.w, self.w.q.get(qid)
        if r is None or not self.status_none(qid):
            return False
        races = int(r["RequiredRaces"])
        if races and not races & self.race:
            return False
        ex = int(r["ExclusiveGroup"])
        if ex > 0 and any(o != qid and (o in self.rewarded or o in self.log) for o in w.groups[ex]):
            return False
        for mp, neg in w.cond.get(qid, []):
            if (self.map == mp) == neg:
                return False
        prevs = w.prev.get(qid, [])
        if not prevs:
            return True
        for p in prevs:
            pr = w.q.get(abs(p))
            if pr is None:
                continue
            pex = int(pr["ExclusiveGroup"])
            if p > 0 and abs(p) in self.rewarded:
                if pex >= 0 or all(o in self.rewarded for o in w.groups[pex] if o != abs(p)):
                    return True
            if p < 0 and not self.status_none(abs(p)):
                if pex >= 0 or all(not self.status_none(o) for o in w.groups[pex] if o != abs(p)):
                    return True
        return False

    def npc_offers(self, qid):
        return any(m == self.map for _, m in self.w.starters.get(qid, ())) and self.can_take(qid)


SCRIPT_GRANTS = {  # quest rewarded -> quest force-added by tanaan_jungle.cpp
    34420: [34422],                    # npc_archmage_khadgar::OnQuestReward (Cost of War -> Blaze of Glory)
    34422: [34423],                    # OnQuestReward (Blaze of Glory -> Altar Altercation)
    34446: [HORDE_EXIT], 35884: [ALLY_EXIT],  # npc_tanaan_khadgar_final::OnQuestReward
}


def walk(world, race, use_scripts=True):
    p = Player(world, race)
    p.log.add(34398)                   # playerScript_add_tanaan_for_max_level
    order, script_used = [], []
    exit_q = HORDE_EXIT if race == HORDE_ORC else ALLY_EXIT
    for _ in range(200):
        progressed = False
        for qid in sorted(p.log - {exit_q}):
            p.log.discard(qid); p.rewarded.add(qid); order.append(qid); progressed = True
            for g in (SCRIPT_GRANTS.get(qid, []) if use_scripts else []):
                if p.status_none(g):
                    if not p.can_take(g):
                        script_used.append(g)
                    p.log.add(g)
        for qid in sorted(world.q):
            if qid in (HORDE_EXIT, ALLY_EXIT, 36881, 7490, 7495, 35500):
                continue
            if p.npc_offers(qid):
                p.log.add(qid); progressed = True
        if exit_q in p.log or not progressed:
            break
    return order, exit_q in p.log, script_used


def check(name, ok, detail=""):
    print(f"  [{'PASS' if ok else 'FAIL'}] {name}{(' - ' + detail) if detail else ''}")
    return ok


results = []
for label, pre in (("PRE-FIX (backup values)", True), ("LIVE (after fix)", False)):
    w = World(pre)
    print(f"\n=== {label}")
    for fname, race in (("Horde", HORDE_ORC), ("Alliance", ALLY_HUMAN)):
        order, reached, forced = walk(w, race)
        _, reached_db_only, _ = walk(w, race, use_scripts=False)
        print(f"  {fname}: {len(order)} quests rewarded, reaches hand-off quest: {reached}; "
              f"quests that only a script AddQuest could grant: {sorted(set(forced)) or 'none'}")
        print(f"    order: {' > '.join(map(str, order))}")
    fresh = Player(w, HORDE_ORC); fresh.log.add(34398)
    fresh_a = Player(w, ALLY_HUMAN); fresh_a.log.add(34398)
    skip = [x for x in (HORDE_EXIT,) if fresh.npc_offers(x)] + [x for x in (ALLY_EXIT,) if fresh_a.npc_offers(x)]
    kal = Player(w, HORDE_ORC); kal.map = 1; kal.rewarded |= {34398, 35933, 34392, 34393}
    leak = [x for x in (35933, 34392, 34393, 34420) if kal.npc_offers(x)]
    tan = Player(w, HORDE_ORC)
    bwl_in_tanaan = tan.npc_offers(36881)
    horde_altar = Player(w, HORDE_ORC); horde_altar.rewarded |= {34398, 35933, 34392, 34393, 34420, 34422}
    board = Player(w, HORDE_ORC); board.map = 1
    ven_h = Player(w, HORDE_ORC); ven_h.rewarded |= {34398, 35933, 34392, 34393, 34420}
    ven_a = Player(w, ALLY_HUMAN); ven_a.rewarded |= {34398, 35933, 34392, 34393, 34420}
    base = {34398, 35933, 34392, 34393, 34420}
    skip_h = Player(w, HORDE_ORC); skip_h.rewarded |= base | {34421, 35241}
    skip_a = Player(w, ALLY_HUMAN); skip_a.rewarded |= base | {35240, 35242}
    results.append((label, [
        check("Horde side quests (34421+35241) do NOT unlock 35005/34439 (main-chain skip)",
              not skip_h.can_take(35005) and not skip_h.can_take(34439)),
        check("Alliance side quest 35240 does NOT unlock 34423 without Blaze of Glory", not skip_a.can_take(34423)),
        check("Vengeance: Horde gets 35241 (Ashka -> Thrall), Alliance gets 35242 (Rephuura -> Maraad)",
              ven_h.can_take(35241) and not ven_h.can_take(35242) and ven_a.can_take(35242) and not ven_a.can_take(35241)),
        check("hand-off quests NOT offered at intro start", not skip, f"offered: {skip}" if skip else ""),
        check("Tanaan quests NOT offered by the Kalimdor Khadgar spawn (map 1)", not leak, f"offered: {leak}" if leak else ""),
        check("BWL-36881 NOT offered on the Tanaan map", not bwl_in_tanaan),
        check("Horde can take 34423 through DB rules after Blaze of Glory", horde_altar.can_take(34423)),
        check("34398 takeable from a Warchief's Command board", board.npc_offers(34398)),
        check("34393 / 34420 not auto-complete", not w.autocomplete(34393) and not w.autocomplete(34420)),
    ]))

print("\nSUMMARY")
for label, oks in results:
    print(f"  {label}: {sum(oks)}/{len(oks)} checks pass")
