import sys, collections, re
P = r"C:\Users\murdoc\AppData\Local\Temp\claude\c--Users-murdoc-Desktop-TrinityCore-6-2-3-20886-build-bin-Release\9bfb7eb8-a4eb-469b-a001-005cf77c1057\scratchpad\update_object_dump.log"
TYPES = {2:"Player",3:"Item",5:"MOTransport",7:"Unit",8:"Vehicle",9:"Pet",10:"GO",11:"DynObj",12:"AT",13:"Corpse",15:"Scene",6:"Conv"}
def pguid(b, i):
    lm, hm = b[i], b[i+1]; i += 2
    lo = hi = 0
    for k in range(8):
        if lm >> k & 1: lo |= b[i] << (8*k); i += 1
    for k in range(8):
        if hm >> k & 1: hi |= b[i] << (8*k); i += 1
    return (hi >> 58) & 0x3F, (hi >> 6) & 0x7FFFFF, lo, i
def packets(start_index):
    n = -1; cur = None
    with open(P, "rb") as f:
        f.seek(start_index)
        for line in f:
            if line.startswith(b"SMSG_UPDATE_OBJECT size="):
                if cur is not None: yield cur
                cur = [int(line.split(b"=")[1].split()[0]), bytearray()]
            elif line.startswith(b"---"):
                continue
            elif cur is not None:
                try: cur[1] += bytes.fromhex(line.decode().strip())
                except ValueError: pass
    if cur is not None: yield cur
def parse(size, b):
    out = {"size": size}
    try:
        out["count"] = int.from_bytes(b[0:4], "little"); out["map"] = int.from_bytes(b[4:6], "little")
        i = 6; has = b[i] >> 7; i += 1; g = []
        if has:
            dc = int.from_bytes(b[i:i+2], "little"); tot = int.from_bytes(b[i+2:i+6], "little"); i += 6
            for _ in range(tot):
                if i + 2 > len(b): break
                t, e, lo, i = pguid(b, i); g.append((t, e, lo))
        out["oor"] = g
        out["dsize"] = int.from_bytes(b[i:i+4], "little"); i += 4
        out["utype"] = b[i]; i += 1
        t, e, lo, i = pguid(b, i); out["first"] = (t, e, lo)
    except IndexError: pass
    return out
if __name__ == "__main__":
    start = int(sys.argv[1]) if len(sys.argv) > 1 else 0
    for size, b in packets(start):
        pass
