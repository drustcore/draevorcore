import math
from terrain_height import height
from navmesh_height import heights
def slope(x, y):
    # max terrain rise over 1 yd in 4 directions
    h = height(1116, x, y)
    return max(abs(height(1116, x + dx, y + dy) - h) for dx, dy in ((1,0),(-1,0),(0,1),(0,-1)))
for name, (px, py) in (("Draka POI 32979", (6584, 4014)), ("Drek'Thar POI 32980#5", (6583, 4012))):
    cands = []
    for i in range(-16, 17):
        for j in range(-16, 17):
            x, y = px + i * 0.5, py + j * 0.5
            d = math.hypot(x - px, y - py)
            if d > 8: continue
            n = heights(1116, x, y)
            if not n: continue
            t = height(1116, x, y)
            nz = max(h for h, a, f in n)
            if abs(nz - t) > 1.0: continue          # navmesh on a model, not terrain
            s = slope(x, y)
            if s > 0.7: continue                    # < ~35 deg
            cands.append((round(d, 1), x, y, round(t, 2), round(nz, 2), round(s, 2)))
    cands.sort()
    print(name, "- nearest walkable, gentle, on terrain (dist, x, y, terrain z, navmesh z, slope/yd):")
    seen_top = seen_base = 0
    for c in cands:
        top = c[3] > 100
        if top and seen_top < 4: print("  top ", c); seen_top += 1
        if not top and seen_base < 4: print("  base", c); seen_base += 1
