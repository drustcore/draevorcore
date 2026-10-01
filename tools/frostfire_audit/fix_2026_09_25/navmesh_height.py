"""Walkable surface heights (terrain + WMO/M2 collision) at (x, y) from the worldserver's .mmtile navmesh.

Layout: MmapTileHeader (MapDefines.h) + Detour tile (DetourNavMesh.cpp dtNavMesh::addTile).
Detour space = (wow_y, wow_z, wow_x) (PathGenerator uses {y, z, x}).
"""
import struct, sys, os

DATA = r"C:\Users\murdoc\Desktop\Draenor-Core\build\bin\RelWithDebInfo\data\mmaps"
SIZE = 533.33333

def a4(n):
    return (n + 3) & ~3

def load_tile(mapid, gx, gy):
    path = os.path.join(DATA, "%04i%02i%02i.mmtile" % (mapid, gx, gy))
    buf = open(path, "rb").read()
    magic, dtver, mmver, size = struct.unpack_from("<4I", buf, 0)
    hdr_len = len(buf) - size
    d = buf[hdr_len:]
    h = struct.unpack_from("<15i3f3f3ff", d, 0)
    (dmagic, dver, tx, ty, layer, uid, polyCount, vertCount, maxLinkCount, detailMeshCount,
     detailVertCount, detailTriCount, bvNodeCount, offMeshConCount, offMeshBase) = h[:15]
    assert dmagic == (ord('D') << 24 | ord('N') << 16 | ord('A') << 8 | ord('V')), hex(dmagic)
    p = a4(100)
    verts = struct.unpack_from("<%df" % (3 * vertCount), d, p); p += a4(12 * vertCount)
    polys = []
    for i in range(polyCount):
        o = p + 32 * i
        firstLink = struct.unpack_from("<I", d, o)[0]
        pv = struct.unpack_from("<6H", d, o + 4)
        flags, vc, at = struct.unpack_from("<HBB", d, o + 28)
        polys.append((pv[:vc], flags, vc, at & 0x3f, at >> 6))
    p += a4(32 * polyCount)
    p += a4(16 * maxLinkCount)
    dmesh = [struct.unpack_from("<IIBB", d, p + 12 * i) for i in range(detailMeshCount)]
    p += a4(12 * detailMeshCount)
    dverts = struct.unpack_from("<%df" % (3 * detailVertCount), d, p); p += a4(12 * detailVertCount)
    dtris = struct.unpack_from("<%dB" % (4 * detailTriCount), d, p)
    return dict(mmver=mmver, hdr_len=hdr_len, verts=verts, polys=polys, dmesh=dmesh, dverts=dverts, dtris=dtris)

def tri_height(px, pz, a, b, c):
    # barycentric in the xz plane (Detour dtClosestHeightPointTriangle)
    v0 = (c[0] - a[0], c[2] - a[2]); v1 = (b[0] - a[0], b[2] - a[2]); v2 = (px - a[0], pz - a[2])
    d00 = v0[0] * v0[0] + v0[1] * v0[1]; d01 = v0[0] * v1[0] + v0[1] * v1[1]
    d02 = v0[0] * v2[0] + v0[1] * v2[1]; d11 = v1[0] * v1[0] + v1[1] * v1[1]
    d12 = v1[0] * v2[0] + v1[1] * v2[1]
    den = d00 * d11 - d01 * d01
    if abs(den) < 1e-9:
        return None
    u = (d11 * d02 - d01 * d12) / den
    v = (d00 * d12 - d01 * d02) / den
    eps = 1e-4
    if u >= -eps and v >= -eps and u + v <= 1 + eps:
        return a[1] + (c[1] - a[1]) * u + (b[1] - a[1]) * v
    return None

_tiles = {}
def heights(mapid, x, y):
    gx, gy = int(32 - x / SIZE), int(32 - y / SIZE)
    key = (mapid, gx, gy)
    if key not in _tiles:
        _tiles[key] = load_tile(mapid, gx, gy)
    t = _tiles[key]
    px, pz = y, x  # Detour x = wow y, Detour z = wow x
    V, DV = t["verts"], t["dverts"]
    out = []
    for i, (pv, flags, vc, area, ptype) in enumerate(t["polys"]):
        if ptype != 0:
            continue
        vb, tb, dvc, dtc = t["dmesh"][i]
        def vert(k):
            if k < vc:
                j = pv[k]; return (V[3 * j], V[3 * j + 1], V[3 * j + 2])
            j = vb + k - vc; return (DV[3 * j], DV[3 * j + 1], DV[3 * j + 2])
        for ti in range(dtc):
            b = 4 * (tb + ti)
            tri = [vert(t["dtris"][b + m]) for m in range(3)]
            h = tri_height(px, pz, *tri)
            if h is not None:
                out.append((round(h, 2), area, flags))
                break
    return sorted(set(out))

if __name__ == "__main__":
    for a in sys.argv[1:]:
        x, y = map(float, a.split(",")[:2])
        print("(%.2f, %.2f) walkable z (area, flags): %s" % (x, y, heights(1116, x, y)))
