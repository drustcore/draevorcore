"""Terrain (ADT) height from the worldserver's .map files - same math as GridMap in Map.cpp."""
import struct, sys, os

DATA = r"C:\Users\murdoc\Desktop\Draenor-Core\build\bin\RelWithDebInfo\data\maps"
SIZE = 533.33333
RES = 128
_cache = {}

def load(mapid, gx, gy):
    key = (mapid, gx, gy)
    if key in _cache:
        return _cache[key]
    path = os.path.join(DATA, "%04u_%02u_%02u.map" % (mapid, gx, gy))
    with open(path, "rb") as f:
        buf = f.read()
    hdr = struct.unpack_from("<4s4s4s8I", buf, 0)
    hoff = hdr[5]
    fourcc, flags, gh, gmax = struct.unpack_from("<4sIff", buf, hoff)
    p = hoff + 16
    g = {"flags": flags, "gh": gh}
    if flags & 1:
        g["kind"] = "flat"
    elif flags & 2:
        g["kind"] = "u16"
        g["V9"] = struct.unpack_from("<%dH" % (129 * 129), buf, p); p += 2 * 129 * 129
        g["V8"] = struct.unpack_from("<%dH" % (128 * 128), buf, p)
        g["mul"] = (gmax - gh) / 65535
    elif flags & 4:
        g["kind"] = "u8"
        g["V9"] = struct.unpack_from("<%dB" % (129 * 129), buf, p); p += 129 * 129
        g["V8"] = struct.unpack_from("<%dB" % (128 * 128), buf, p)
        g["mul"] = (gmax - gh) / 255
    else:
        g["kind"] = "float"
        g["V9"] = struct.unpack_from("<%df" % (129 * 129), buf, p); p += 4 * 129 * 129
        g["V8"] = struct.unpack_from("<%df" % (128 * 128), buf, p)
    _cache[key] = g
    return g

def height(mapid, x, y):
    gx = int(32 - x / SIZE)
    gy = int(32 - y / SIZE)
    g = load(mapid, gx, gy)
    if g["kind"] == "flat":
        return g["gh"]
    fx = RES * (32 - x / SIZE)
    fy = RES * (32 - y / SIZE)
    xi, yi = int(fx), int(fy)
    fx -= xi; fy -= yi
    xi &= RES - 1; yi &= RES - 1
    V9, V8 = g["V9"], g["V8"]
    h5 = 2 * V8[xi * 128 + yi]
    if fx + fy < 1:
        if fx > fy:
            h1 = V9[xi * 129 + yi]; h2 = V9[(xi + 1) * 129 + yi]
            a, b, c = h2 - h1, h5 - h1 - h2, h1
        else:
            h1 = V9[xi * 129 + yi]; h3 = V9[xi * 129 + yi + 1]
            a, b, c = h5 - h1 - h3, h3 - h1, h1
    else:
        if fx > fy:
            h2 = V9[(xi + 1) * 129 + yi]; h4 = V9[(xi + 1) * 129 + yi + 1]
            a, b, c = h2 + h4 - h5, h4 - h2, h5 - h4
        else:
            h3 = V9[xi * 129 + yi + 1]; h4 = V9[(xi + 1) * 129 + yi + 1]
            a, b, c = h4 - h3, h3 + h4 - h5, h5 - h4
    v = a * fx + b * fy + c
    if g["kind"] == "float":
        return v
    return v * g["mul"] + g["gh"]

if __name__ == "__main__":
    pts = [tuple(map(float, a.split(","))) for a in sys.argv[1:]]
    for p in pts:
        x, y = p[0], p[1]
        z = p[2] if len(p) > 2 else None
        h = height(1116, x, y)
        print("(%.2f, %.2f)%s  terrain=%.2f%s" % (x, y, "" if z is None else " z=%.2f" % z, h,
              "" if z is None else "  z-terrain=%+.2f" % (z - h)))
