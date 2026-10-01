"""For each create of a garrison building GO, find whether a later update packet removes the same GUID soon after."""
import sys; sys.path.insert(0, ".")
import uo_parse as u
BUILDINGS = {230412}          # Garrison Building Horde Barracks V1
pending = {}                  # low -> packet index of create
events = []
for idx, (size, b) in enumerate(u.packets(0)):
    r = u.parse(size, b)
    if r.get("utype") in (1, 2) and "first" in r and r["first"][0] == 10 and r["first"][1] in BUILDINGS:
        pending[r["first"][2]] = (idx, r.get("count"), r.get("utype"))
    for t, e, lo in r.get("oor", []):
        if lo in pending:
            ci, cnt, ut = pending.pop(lo)
            events.append((ci, idx, idx - ci, "removed", r.get("count")))
    for lo, (ci, cnt, ut) in list(pending.items()):
        if idx - ci > 400:
            events.append((ci, None, None, "kept", cnt)); pending.pop(lo)
for lo, (ci, cnt, ut) in pending.items(): events.append((ci, None, None, "kept(end)", cnt))
for e in sorted(events): print(*e)
print("removed", sum(1 for e in events if e[3] == "removed"), "kept", sum(1 for e in events if e[3].startswith("kept")))
