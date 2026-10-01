from terrain_height import height
from navmesh_height import heights
ys = list(range(4030, 3993, -3))
print("rows: wow x (north up); cols: wow y (west->east). cell = terrain / navmesh ('-' = no walkable poly)")
print("x|y   " + " ".join("%11d" % y for y in ys))
for x in range(6600, 6560, -3):
    cells = []
    for y in ys:
        t = height(1116, x, y); n = heights(1116, x, y)
        cells.append("%5.1f/%-5s" % (t, ("%.1f" % max(h for h, a, f in n)) if n else "-"))
    print("%d " % x + " ".join(cells))
