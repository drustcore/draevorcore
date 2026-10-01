import sys, collections
sys.path.insert(0, ".")
import uo_parse as u
lo_i, hi_i = int(sys.argv[1]), int(sys.argv[2])
P = u.P
idx = 0; cur = None; res = []
with open(P, "rb") as f:
    for line in f:
        if line.startswith(b"SMSG_UPDATE_OBJECT size="):
            if cur is not None: res.append(cur)
            idx += 1
            if idx > hi_i: cur = None; break
            cur = (idx, int(line.split(b"=")[1].split()[0]), bytearray()) if idx >= lo_i else None
        elif cur is not None and not line.startswith(b"---"):
            try: cur[2].extend(bytes.fromhex(line.decode().strip()))
            except ValueError: pass
if cur is not None: res.append(cur)
creates = collections.Counter(); destroys = collections.Counter(); maps = collections.Counter()
for i, size, b in res:
    r = u.parse(size, b)
    maps[r.get("map")] += 1
    for t, e, l in r.get("oor", []): destroys[(u.TYPES.get(t, t), e)] += 1
    if r.get("utype") in (1, 2) and "first" in r:
        t, e, l = r["first"]; creates[(u.TYPES.get(t, t), e, r.get("count"))] += 1
print("packets", len(res), "maps", maps.most_common(5))
print("first-create (type, entry, blockcount):", creates.most_common(25))
print("destroyed:", destroys.most_common(15))
