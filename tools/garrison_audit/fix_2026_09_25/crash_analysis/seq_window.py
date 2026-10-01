import sys; sys.path.insert(0, ".")
import uo_parse as u
lo, hi = int(sys.argv[1]), int(sys.argv[2])
for idx, (size, b) in enumerate(u.packets(0)):
    if idx < lo: continue
    if idx > hi: break
    r = u.parse(size, b)
    f = r.get("first"); f = (u.TYPES.get(f[0], f[0]), f[1]) if f else None
    oor = r.get("oor", [])
    print(idx, size, "cnt", r.get("count"), "map", r.get("map"), "ut", r.get("utype"), "first", f, "oor", len(oor), [(u.TYPES.get(t,t), e) for t, e, l in oor][:4])
