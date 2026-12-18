# -*- coding: utf-8 -*-
"""v2: Derive PLECS terminal pixel offsets with segment-orientation-typed constraints.

Constraint types:
 TYPED  : polyline run has >=2 vertices next to the terminal. Segment V2->V1 is
          H or V; the terminal->V1 segment must be perpendicular (V1 is a true
          corner / user vertex), so one axis of the offset is pinned exactly:
            V2->V1 vertical   => terminal->V1 horizontal => oy = V1.y - Pos.y
            V2->V1 horizontal => terminal->V1 vertical   => ox = V1.x - Pos.x
          (also holds when terminal == V1)
 DISJ   : only one adjacent vertex known (single-point run, or branch-node
          adjacency): dx == ox OR dy == oy.
Solve: majority vote on typed pins per axis; fill missing axes from forced
disjunctive votes; report all conflicts.
"""
import base64, re, sys, os, json
from collections import defaultdict, Counter

FILES = [
    r"C:\Users\liaoliusheng\Desktop\电力电子主拓扑仿真\单相整流器.plecs",
    r"C:\Users\liaoliusheng\Desktop\电力电子主拓扑仿真\单相有源电力滤波装置6.plecs",
    r"C:\Users\liaoliusheng\Desktop\电力电子主拓扑仿真\单项逆变PR闭环控制.plecs",
    r"C:\Users\liaoliusheng\Desktop\电力电子主拓扑仿真\三相逆变PR控制.plecs",
    r"C:\Users\liaoliusheng\Desktop\电力电子主拓扑仿真\buck电路闭环控制.plecs",
    r"C:\Users\liaoliusheng\Desktop\电力电子主拓扑仿真\boost电路闭环控制.plecs",
    r"C:\Plexim Plecs 4.8.2\PLECS 4.8 (64 bit)\demos\buck_converter_with_voltage_controls\buck_converter_with_voltage_controls.plecs",
    r"C:\Users\liaoliusheng\Desktop\电力电子主拓扑仿真\单相整流器_电流闭环PF可调.plecs",  # hand-authored; EXCLUDED from solving, kept out below
]
GUI_FILES = set(FILES[:7])

def read_lines(path):
    with open(path, "rb") as f:
        text = f.read().decode("latin-1")
    raw = text.split("\n")
    lines, buf = [], None
    for ln in raw:
        if buf is not None:
            buf += " " + ln.strip()
            if buf.count("[") <= buf.count("]"):
                lines.append(buf); buf = None
            continue
        s = ln.rstrip("\r")
        if s.count("[") > s.count("]"):
            buf = s
        else:
            lines.append(s)
    if buf: lines.append(buf)
    return lines

def parse_blocks(lines):
    root = {"name": "ROOT", "entries": [], "children": []}
    stack = [root]
    for ln in lines:
        s = ln.strip()
        if not s or s.startswith('"'):
            continue
        if s == "}":
            if len(stack) > 1: stack.pop()
            continue
        m = re.match(r"^([A-Za-z_][A-Za-z0-9_]*)\s*\{\s*$", s)
        if m:
            node = {"name": m.group(1), "entries": [], "children": []}
            stack[-1]["children"].append(node)
            stack.append(node)
            continue
        m = re.match(r"^([A-Za-z_][A-Za-z0-9_]*)\s+(.*)$", s)
        if m:
            stack[-1]["entries"].append((m.group(1), m.group(2).strip()))
    return root

def get(node, key, default=None):
    for k, v in node["entries"]:
        if k == key: return v
    return default

def parse_name(val):
    if val is None: return None
    val = val.strip()
    if val.startswith("base64"):
        b64 = re.search(r'"([^"]*)"', val).group(1)
        return "b64:" + base64.b64decode(b64).decode("utf-8", "replace")
    m = re.match(r'^"(.*)"$', val, re.S)
    return m.group(1) if m else val

def parse_points(val):
    m = re.match(r"^\[(.*)\]$", val.strip(), re.S)
    if not m: return []
    pts = []
    for pair in m.group(1).split(";"):
        pair = pair.strip()
        if not pair: continue
        xs = [p.strip() for p in pair.split(",")]
        pts.append((float(xs[0]), float(xs[1])))
    return pts

typed_pins = defaultdict(list)   # key -> [(axis,val,evidence)]
disj = defaultdict(list)         # key -> [(dx,dy,evidence)]
all_adj = defaultdict(list)      # key -> [(dx,dy,evidence)] every adjacency for final validation

SUBTYPE_PARAMS = {
    "Sum": ["IconShape", "Inputs"],
    "SignalMux": ["Width"],
    "SignalDemux": ["Width"],
    "Product": ["Inputs"],
    "LogicalOperator": ["Operator", "Inputs"],
}
NIN_TYPES = {"Scope", "XYPlot"}

def walk_schematic(schem, scope, fname):
    comps = {}
    conns = [ch for ch in schem["children"] if ch["name"] == "Connection"]
    # terminal count per instance (for Scope-like)
    maxterm = Counter()
    def scan_terms(node):
        c = parse_name(get(node, "SrcComponent")); t = get(node, "SrcTerminal")
        if c: maxterm[c] = max(maxterm[c], int(t))
        c = parse_name(get(node, "DstComponent")); t = get(node, "DstTerminal")
        if c: maxterm[c] = max(maxterm[c], int(t))
        for ch in node["children"]:
            if ch["name"] == "Branch": scan_terms(ch)
    for cn in conns: scan_terms(cn)

    for ch in schem["children"]:
        if ch["name"] != "Component": continue
        ctype = get(ch, "Type")
        nm = parse_name(get(ch, "Name"))
        pos = get(ch, "Position")
        if pos is None or nm is None: continue
        px, py = parse_points(pos)[0]
        params = {}
        for sub in ch["children"]:
            if sub["name"] == "Parameter":
                params[parse_name(get(sub, "Variable"))] = (get(sub, "Value") or "").strip('"')
        bits = [("%s=%s" % (p, params[p])) for p in SUBTYPE_PARAMS.get(ctype, []) if p in params]
        fr = get(ch, "Frame")
        if fr: bits.append("Frame=%s" % re.sub(r"\s+", "", fr))
        if ctype in NIN_TYPES: bits.append("Nin=%d" % maxterm[nm])
        comps[nm] = dict(type=ctype, x=px, y=py, dir=get(ch, "Direction", "up"),
                         flip=get(ch, "Flipped", "off"), sub=",".join(bits), name=nm)
        # find nested schematics anywhere inside this component
        def find_schem(node):
            for sub in node["children"]:
                if sub["name"] == "Schematic":
                    walk_schematic(sub, scope + "/" + nm, fname)
                else:
                    find_schem(sub)
        find_schem(ch)

    for cn in conns:
        handle_connection(cn, comps, scope, fname)

def key_of(c, term):
    return (c["type"], c["dir"], c["flip"], c["sub"], int(term))

def add_typed(c, term, v1, v2, ev):
    dx, dy = v1[0]-c["x"], v1[1]-c["y"]
    all_adj[key_of(c, term)].append((dx, dy, ev))
    if v1 == v2:
        return add_disj_raw(c, term, v1, ev + " (dupPt)")
    if v2[0] == v1[0] and v2[1] != v1[1]:      # V2->V1 vertical -> pin oy
        typed_pins[key_of(c, term)].append(("y", dy, ev + " pin_oy"))
    elif v2[1] == v1[1] and v2[0] != v1[0]:    # horizontal -> pin ox
        typed_pins[key_of(c, term)].append(("x", dx, ev + " pin_ox"))
    else:                                       # diagonal prev segment
        disj[key_of(c, term)].append((dx, dy, ev + " (diagPrev)"))

def add_disj_raw(c, term, v1, ev):
    dx, dy = v1[0]-c["x"], v1[1]-c["y"]
    disj[key_of(c, term)].append((dx, dy, ev))
    all_adj[key_of(c, term)].append((dx, dy, ev))

def handle_connection(conn, comps, scope, fname):
    src = parse_name(get(conn, "SrcComponent")); sterm = get(conn, "SrcTerminal")
    dst = parse_name(get(conn, "DstComponent")); dterm = get(conn, "DstTerminal")
    pv = get(conn, "Points")
    pts = parse_points(pv) if pv else []
    brs = [b for b in conn["children"] if b["name"] == "Branch"]
    scomp = comps.get(src); dcomp = comps.get(dst) if dst else None
    base = os.path.basename(fname)
    ev = "%s%s %s.T%s" % (base, scope, src, sterm)
    if scomp and pts:
        if len(pts) >= 2:
            add_typed(scomp, sterm, pts[0], pts[1], ev + " src")
        else:
            add_disj_raw(scomp, sterm, pts[0], ev + " src(1pt)")
    if dcomp and pts:
        ev2 = "%s%s %s.T%s<-%s" % (base, scope, dst, dterm, src)
        if len(pts) >= 2:
            add_typed(dcomp, dterm, pts[-1], pts[-2], ev2 + " dst")
        else:
            add_disj_raw(dcomp, dterm, pts[-1], ev2 + " dst(1pt)")
    anchor2 = (pts[-2] if len(pts) >= 2 else None)
    anchor = (pts[-1] if pts else None)
    for br in brs:
        handle_branch(br, anchor, anchor2, comps, scope, fname, base)

def handle_branch(br, anchor, anchor2, comps, scope, fname, base):
    pv = get(br, "Points")
    pts = parse_points(pv) if pv else []
    chain = ([anchor2] if anchor2 else []) + ([anchor] if anchor else []) + pts
    dst = parse_name(get(br, "DstComponent")); dterm = get(br, "DstTerminal")
    dcomp = comps.get(dst) if dst else None
    if dcomp and chain:
        ev = "%s%s %s.T%s<-br" % (base, scope, dst, dterm)
        if pts and len(chain) >= 2:
            add_typed(dcomp, dterm, chain[-1], chain[-2], ev)
        else:  # no own points: adjacent vertex is the branch node
            add_disj_raw(dcomp, dterm, chain[-1], ev + "(node)")
    new_anchor = chain[-1] if chain else None
    new_anchor2 = chain[-2] if len(chain) >= 2 else None
    # NOTE: if this branch has sub-branches, the split node = new_anchor. Passing
    # new_anchor2 for typed pins of pointless sub-branches would be wrong (the
    # node is not a corner) — but we only use typed when the SUB-branch has own
    # points, in which case chain[-2] == the node == real segment start. OK.
    for sub in br["children"]:
        if sub["name"] == "Branch":
            handle_branch(sub, new_anchor, new_anchor2, comps, scope, fname, base)

def solve_key(key):
    """returns ox, oy, conf_x, conf_y, notes"""
    tp = typed_pins.get(key, [])
    dj = disj.get(key, [])
    notes = []
    def majority(axis):
        vals = Counter(v for a, v, _ in tp if a == axis)
        if not vals: return None, 0
        (best, n), = vals.most_common(1)[:1]
        if len(vals) > 1:
            notes.append("%s-pin conflict %s" % (axis, dict(vals)))
        return best, n
    ox, nx = majority("x")
    oy, ny = majority("y")
    # fill missing axes from forced disjunctive votes
    def forced_votes(missing_axis):
        votes = Counter()
        for dx, dy, _ in dj:
            if missing_axis == "x":
                if oy is not None and dy == oy: continue   # explained by y
                votes[dx] += 1
            else:
                if ox is not None and dx == ox: continue
                votes[dy] += 1
        return votes
    fx = fy = 0
    if ox is None:
        v = forced_votes("x")
        if v:
            best, n = v.most_common(1)[0]
            if len(v) == 1 and abs(best) <= 60:
                ox, fx = best, n
            elif len(v) > 1:
                notes.append("x forced-vote ambiguous %s" % dict(v.most_common(4)))
    if oy is None:
        v = forced_votes("y")
        if v:
            best, n = v.most_common(1)[0]
            if len(v) == 1 and abs(best) <= 60:
                oy, fy = best, n
            elif len(v) > 1:
                notes.append("y forced-vote ambiguous %s" % dict(v.most_common(4)))
    # validation against every adjacency
    bad = []
    for dx, dy, e in all_adj.get(key, []):
        okx = ox is not None and dx == ox
        oky = oy is not None and dy == oy
        if not (okx or oky) and ox is not None and oy is not None:
            bad.append("adj(%g,%g) %s" % (dx, dy, e))
    def conf(n, f):
        if n >= 2: return "high(%d pins)" % n
        if n == 1 and f == 0: return "med(1 pin)"
        if n == 1: return "med(1pin+%dforced)" % f
        if f >= 2: return "med(%d forced)" % f
        if f == 1: return "low(1 forced)"
        return "none"
    return ox, oy, conf(nx, fx), conf(ny, fy), notes, bad

def fmt(v):
    return "?" if v is None else ("%+g" % v)

def main():
    for f in FILES:
        if f not in GUI_FILES:
            continue
        root = parse_blocks(read_lines(f))
        def find_schems(node):
            for ch in node["children"]:
                if ch["name"] == "Schematic":
                    walk_schematic(ch, "", f)
                else:
                    find_schems(ch)
        find_schems(root)
        sys.stderr.write("parsed %s\n" % os.path.basename(f))

    sigs = defaultdict(set)
    for key in set(list(typed_pins) + list(disj) + list(all_adj)):
        sigs[key[:4]].add(key[4])
    for sig in sorted(sigs, key=lambda s: (s[0], s[3], s[1], s[2])):
        ctype, d, fl, sub = sig
        print("%s%s | dir=%s flip=%s" % (ctype, (" [%s]" % sub) if sub else "", d, fl))
        for term in sorted(sigs[sig]):
            key = sig + (term,)
            ox, oy, cx, cy, notes, bad = solve_key(key)
            nadj = len(all_adj.get(key, []))
            print("   T%-2d = (%s, %s)   x:%s y:%s  adj=%d" % (term, fmt(ox), fmt(oy), cx, cy, nadj))
            evs = [e for _, _, e in (typed_pins.get(key, []))][:2] + \
                  [e for _, _, e in disj.get(key, [])][:1]
            for e in evs[:3]:
                print("        %s" % e)
            for n in notes: print("        NOTE: %s" % n)
            for b in bad[:4]: print("        VIOLATION: %s" % b)
        print("-" * 90)

if __name__ == "__main__":
    main()
