# -*- coding: utf-8 -*-
"""Histogram of canonical on-axis (lead-axis) vertex distances for chosen types:
the mode near the minimum = terminal offset (corners dropped exactly at terminals)."""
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

WANT = [
    ("MosfetWithDiode", "", 1), ("MosfetWithDiode", "", 2),
    ("Capacitor", "", 1), ("Capacitor", "", 2),
    ("Inductor", "", 1), ("Inductor", "", 2),
    ("ACVoltageSource", "", 1), ("ACVoltageSource", "", 2),
    ("Ammeter", "", 1), ("Ammeter", "", 2),
    ("Gain", "", 2), ("Integrator", "", 1), ("Integrator", "", 2),
    ("Saturation", "", 1), ("Saturation", "", 2),
    ("SineGenerator", "", 1), ("TriangleGenerator", "", 1),
    ("Sum [IconShape=1,Inputs=+-]", None, 1),
    ("Sum [IconShape=1,Inputs=++]", None, 1),
    ("Product [IconShape=1,Inputs=2]", None, 1),
    ("Product [IconShape=1,Inputs=**]", None, 1),
    ("TransferFunction", "Frame=[-30,-15;30,15]", 1),
    ("TransferFunction", "Frame=[-30,-15;30,15]", 2),
    ("DiscreteTransferFunction", "Frame=[-30,-15;30,15]", 2),
    ("RelationalOperator", "", 1), ("RelationalOperator", "", 2), ("RelationalOperator", "", 3),
    ("PlecsProbe", "", 1), ("From", "", 1), ("Goto", "", 1),
    ("SignalMux [Width=2]", None, 1), ("SignalMux [Width=3]", None, 1),
    ("Output", "", 1), ("Comparator", "", 1), ("Comparator", "", 2), ("Comparator", "", 3),
    ("Scope [Nin=1]", None, 1), ("Scope [Nin=2]", None, 1), ("Scope [Nin=2]", None, 2),
    ("LogicalOperator [Operator=6,Inputs=1]", None, 1),
    ("LogicalOperator [Operator=6,Inputs=1]", None, 2),
    ("LogicalOperator [Operator=6,Inputs=2]", None, 1),
]

def match(spec, ctype, sub):
    name, subspec, _ = spec
    if subspec is None:
        # name carries "[sub]" descriptor
        base, _, subs = name.partition(" [")
        return ctype == base and sub == subs.rstrip("]")
    return ctype == name and sub == subspec

agg_u = defaultdict(Counter)   # (specname, term) -> Counter of du (when dv on-axis?)...
agg_v = defaultdict(Counter)
for key, entries in P.adj.items():
    ctype, d, fl, sub, t = key
    for spec in WANT:
        if spec[2] != t or not match(spec, ctype, sub):
            continue
        m = matmul(R[d], M[fl]); mi = inv(m)
        for dx, dy, ev, is_t in entries:
            du, dv = apply(mi, dx, dy)
            if du == 0:
                agg_v[(spec[0] if spec[1] is None else "%s [%s]" % (spec[0], spec[1]), t)][dv] += 1
            if dv == 0:
                agg_u[(spec[0] if spec[1] is None else "%s [%s]" % (spec[0], spec[1]), t)][du] += 1

names = []
for spec in WANT:
    nm = spec[0] if spec[1] is None else "%s [%s]" % (spec[0], spec[1])
    if (nm, spec[2]) not in names:
        names.append((nm, spec[2]))
for nm, t in names:
    cu = agg_u.get((nm, t), Counter())
    cv = agg_v.get((nm, t), Counter())
    print("%s T%d" % (nm, t))
    print("   du|dv=0 : %s" % dict(sorted(cu.items(), key=lambda kv: -kv[1])[:7]))
    print("   dv|du=0 : %s" % dict(sorted(cv.items(), key=lambda kv: -kv[1])[:7]))
