import struct, sys
EXE = r"C:\Users\murdoc\Downloads\World of Warcraft 6.2.3.20779 enUS\Wow-64-Patched-Offline.exe"
d = open(EXE, "rb").read()
pe = struct.unpack_from("<I", d, 0x3c)[0]
nsec = struct.unpack_from("<H", d, pe + 6)[0]
opt = pe + 24
optsz = struct.unpack_from("<H", d, pe + 20)[0]
secs = []
for i in range(nsec):
    o = opt + optsz + 40 * i
    name = d[o:o + 8].rstrip(b"\0").decode()
    vsz, va, rsz, rptr = struct.unpack_from("<IIII", d, o + 8)
    secs.append((name, va, vsz, rptr, rsz))
def off(rva):
    for n, va, vsz, rp, rs in secs:
        if va <= rva < va + max(vsz, rs):
            return rp + rva - va
exc_rva, exc_sz = struct.unpack_from("<II", d, opt + 112 + 8 * 3)
o = off(exc_rva)
funcs = [struct.unpack_from("<III", d, o + 12 * i) for i in range(exc_sz // 12)]
for a in sys.argv[1:]:
    r = int(a, 16)
    hit = [f for f in funcs if f[0] <= r < f[1]]
    print(a, [(hex(b), hex(e)) for b, e, u in hit])
