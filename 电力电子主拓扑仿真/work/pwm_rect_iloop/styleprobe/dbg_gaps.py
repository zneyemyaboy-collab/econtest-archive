# -*- coding: utf-8 -*-
"""1) Igbt corner histogram (terminals proven +-20) to calibrate cluster reading.
2) Direct (no-Points) connection gap analysis: for aligned pairs, gap along the
   wire = |off_src| + |off_dst| + wirelen; abutted components -> wirelen 0."""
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

direct = []   # (srccomp, sterm, dstcomp, dterm)

orig_handle = P.handle_connection
def patched(conn, comps, scope, fname):
    src = P.parse_name(P.get(conn, "SrcComponent")); sterm = P.get(conn, "SrcTerminal")
    dst = P.parse_name(P.get(conn, "DstComponent")); dterm = P.get(conn, "DstTerminal")
    pv = P.get(conn, "Points")
    if pv is None and dst is not None:
        s = comps.get(src); dcp = comps.get(dst)
        if s and dcp:
            direct.append((dict(s), int(sterm), dict(dcp), int(dterm)))
    orig_handle(conn, comps, scope, fname)
P.handle_connection = patched
# rebind inside walk: walk_schematic references handle_connection at module level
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

# 1) Igbt / IgbtWithDiode corner histograms (canonical)
for want in ("Igbt", "IgbtWithDiode", "Voltmeter", "Resistor"):
    for term in (1, 2):
        agg = Counter()
        for key, entries in P.adj.items():
            ctype, d, fl, sub, t = key
            if ctype != want or t != term: continue
            m = matmul(R[d], M[fl]); mi = inv(m)
            for dx, dy, ev, is_t in entries:
                du, dv = apply(mi, dx, dy)
                if du == 0: agg[dv] += 1
        print("%s T%d on-axis dv: %s" % (want, term,
              dict(sorted(agg.items(), key=lambda kv: -kv[1])[:8])))

# 2) direct-pair gaps for pairs where wire is along both leads (vertical canon)
print("\nDirect-connection gap analysis (aligned, lead-to-lead):")
gaps = defaultdict(Counter)
for s, st, dcp, dt, in [(a, b, c, d) for a, b, c, d in direct]:
    # actual delta
    ddx = dcp["x"] - s["x"]; ddy = dcp["y"] - s["y"]
    a = "%s.T%d(%s,%s)" % (s["type"], st, s["dir"], s["flip"])
    b = "%s.T%d(%s,%s)" % (dcp["type"], dt, dcp["dir"], dcp["flip"])
    keyn = tuple(sorted((a, b)))
    if ddx == 0 and ddy != 0:
        gaps[(keyn, "dy")][abs(ddy)] += 1
    elif ddy == 0 and ddx != 0:
        gaps[(keyn, "dx")][abs(ddx)] += 1

INTEREST = ("Capacitor", "Inductor", "MosfetWithDiode", "ACVoltageSource",
            "Ammeter", "Voltmeter", "Resistor", "Diode", "DCVoltageSource", "Igbt")
for (keyn, axis), cnt in sorted(gaps.items()):
    if not any(t in keyn[0] or t in keyn[1] for t in INTEREST):
        continue
    if sum(cnt.values()) < 2:
        continue
    print("  %-60s %s gaps=%s" % (" -- ".join(keyn), axis,
          dict(sorted(cnt.items(), key=lambda kv: kv[0])[:8])))
