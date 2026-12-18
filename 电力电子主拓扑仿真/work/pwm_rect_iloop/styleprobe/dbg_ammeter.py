# -*- coding: utf-8 -*-
import sys, os
from collections import Counter, defaultdict
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import probe_offsets3 as P

R = {"up": ((1,0),(0,1)), "down": ((-1,0),(0,-1)),
     "left": ((0,1),(-1,0)), "right": ((0,-1),(1,0))}
M = {"off": ((1,0),(0,1)), "on": ((1,0),(0,-1))}
def matmul(a,b):
    return tuple(tuple(sum(a[i][k]*b[k][j] for k in range(2)) for j in range(2)) for i in range(2))
def inv(m): return ((m[0][0],m[1][0]),(m[0][1],m[1][1]))
def apply(m,u,v): return (m[0][0]*u+m[0][1]*v, m[1][0]*u+m[1][1]*v)

for f in P.FILES:
    try:
        root = P.parse_blocks(P.read_lines(f))
    except Exception:
        continue
    def find_schems(node):
        for ch in node["children"]:
            if ch["name"] == "Schematic":
                P.walk_schematic(ch, "", f)
            else:
                find_schems(ch)
    find_schems(root)

for term in (1, 2):
    print("== Ammeter T%d canonical samples ==" % term)
    agg = Counter()
    for key, entries in P.adj.items():
        ctype, d, fl, sub, t = key
        if ctype != "Ammeter" or t != term: continue
        m = matmul(R[d], M[fl]); mi = inv(m)
        for dx, dy, ev, is_t in entries:
            du, dv = apply(mi, dx, dy)
            agg[(du, dv)] += 1
    off_axis = [(k, c) for k, c in agg.items() if k[0] != 0]
    print("  du==0 count:", sum(c for k, c in agg.items() if k[0] == 0))
    print("  du!=0 samples (du,dv):count :", sorted(off_axis, key=lambda kc: -kc[1])[:15])
