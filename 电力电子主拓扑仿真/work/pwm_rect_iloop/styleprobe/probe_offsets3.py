# -*- coding: utf-8 -*-
"""v3: PLECS terminal offsets. Typed segment-orientation pins + constrained
enumeration, over the 6 user GUI files + all 93 Plexim demo models."""
import base64, re, sys, os, glob, json
from collections import defaultdict, Counter

USER_FILES = [
    r"C:\Users\liaoliusheng\Desktop\电力电子主拓扑仿真\单相整流器.plecs",
    r"C:\Users\liaoliusheng\Desktop\电力电子主拓扑仿真\单相有源电力滤波装置6.plecs",
    r"C:\Users\liaoliusheng\Desktop\电力电子主拓扑仿真\单项逆变PR闭环控制.plecs",
    r"C:\Users\liaoliusheng\Desktop\电力电子主拓扑仿真\三相逆变PR控制.plecs",
    r"C:\Users\liaoliusheng\Desktop\电力电子主拓扑仿真\buck电路闭环控制.plecs",
    r"C:\Users\liaoliusheng\Desktop\电力电子主拓扑仿真\boost电路闭环控制.plecs",
]
DEMO_FILES = sorted(glob.glob(r"C:\Plexim Plecs 4.8.2\PLECS 4.8 (64 bit)\demos\*\*.plecs"))
FILES = USER_FILES + DEMO_FILES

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

typed_pins = defaultdict(list)   # key -> [(axis, val, evidence)]
adj = defaultdict(list)          # key -> [(dx, dy, evidence, is_typed)] every adjacency

SUBTYPE_PARAMS = {
    "Sum": ["IconShape", "Inputs"],
    "SignalMux": ["Width"],
    "SignalDemux": ["Width"],
    "Product": ["IconShape", "Inputs"],
    "LogicalOperator": ["Operator", "Inputs"],
    "Constant": [],
}
NIN_TYPES = {"Scope", "XYPlot"}

def walk_schematic(schem, scope, fname):
    comps = {}
    conns = [ch for ch in schem["children"] if ch["name"] == "Connection"]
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
    if v1 == v2:
        adj[key_of(c, term)].append((dx, dy, ev + " (dupPt)", False))
        return
    if v2[0] == v1[0] and v2[1] != v1[1]:      # prev segment vertical -> terminal seg horizontal
        typed_pins[key_of(c, term)].append(("y", dy, ev + " pin_oy"))
        adj[key_of(c, term)].append((dx, dy, ev, True))
    elif v2[1] == v1[1] and v2[0] != v1[0]:
        typed_pins[key_of(c, term)].append(("x", dx, ev + " pin_ox"))
        adj[key_of(c, term)].append((dx, dy, ev, True))
    else:
        adj[key_of(c, term)].append((dx, dy, ev + " (diagPrev)", False))

def add_disj(c, term, v1, ev):
    dx, dy = v1[0]-c["x"], v1[1]-c["y"]
    adj[key_of(c, term)].append((dx, dy, ev, False))

def handle_connection(conn, comps, scope, fname):
    src = parse_name(get(conn, "SrcComponent")); sterm = get(conn, "SrcTerminal")
    dst = parse_name(get(conn, "DstComponent")); dterm = get(conn, "DstTerminal")
    pv = get(conn, "Points")
    pts = parse_points(pv) if pv else []
    brs = [b for b in conn["children"] if b["name"] == "Branch"]
    scomp = comps.get(src); dcomp = comps.get(dst) if dst else None
    base = os.path.basename(fname)
    if scomp and pts:
        ev = "%s%s %s.T%s src" % (base, scope, src, sterm)
        if len(pts) >= 2: add_typed(scomp, sterm, pts[0], pts[1], ev)
        else: add_disj(scomp, sterm, pts[0], ev + "(1pt)")
    if dcomp and pts:
        ev = "%s%s %s.T%s<-%s dst" % (base, scope, dst, dterm, src)
        if len(pts) >= 2: add_typed(dcomp, dterm, pts[-1], pts[-2], ev)
        else: add_disj(dcomp, dterm, pts[-1], ev + "(1pt)")
    anchor2 = (pts[-2] if len(pts) >= 2 else None)
    anchor = (pts[-1] if pts else None)
    for br in brs:
        handle_branch(br, anchor, anchor2, comps, scope, base)

def handle_branch(br, anchor, anchor2, comps, scope, base):
    pv = get(br, "Points")
    pts = parse_points(pv) if pv else []
    chain = ([anchor2] if anchor2 else []) + ([anchor] if anchor else []) + pts
    dst = parse_name(get(br, "DstComponent")); dterm = get(br, "DstTerminal")
    dcomp = comps.get(dst) if dst else None
    if dcomp and chain:
        ev = "%s%s %s.T%s<-br" % (base, scope, dst, dterm)
        if pts and len(chain) >= 2:
            add_typed(dcomp, dterm, chain[-1], chain[-2], ev)
        else:
            add_disj(dcomp, dterm, chain[-1], ev + "(node)")
    new_anchor = chain[-1] if chain else None
    new_anchor2 = chain[-2] if len(chain) >= 2 else None
    for sub in br["children"]:
        if sub["name"] == "Branch":
            handle_branch(sub, new_anchor, new_anchor2, comps, scope, base)

LIM = 60

def solve_key(key):
    """-> dict(ox, oy, xconf, yconf, notes, nbad)"""
    notes = []
    tp = typed_pins.get(key, [])
    entries = adj.get(key, [])
    def majority(axis):
        vals = Counter(v for a, v, _ in tp if a == axis)
        if not vals: return None, 0
        best, n = vals.most_common(1)[0]
        if len(vals) > 1:
            notes.append("%s-pin conflict %s" % (axis, dict(vals)))
        return best, n
    ox, npx = majority("x")
    oy, npy = majority("y")

    def coverage(cx, cy):
        cov = 0
        for dx, dy, _, _ in entries:
            if (cx is not None and dx == cx) or (cy is not None and dy == cy):
                cov += 1
        return cov
    n = len(entries)

    # fill missing axes by constrained enumeration (maximize coverage)
    fx = fy = 0
    if ox is None and entries:
        base_cov = coverage(None, oy)
        cands = sorted(set(dx for dx, dy, _, _ in entries if abs(dx) <= LIM))
        scored = sorted(((coverage(c, oy), c) for c in cands), reverse=True)
        if scored and scored[0][0] > base_cov:
            top = scored[0][0]
            tied = [c for cov, c in scored if cov == top]
            if len(tied) == 1:
                ox = tied[0]; fx = top - base_cov
            else:
                notes.append("x ambiguous %s (cov %d)" % (tied, top))
    if oy is None and entries:
        base_cov = coverage(ox, None)
        cands = sorted(set(dy for dx, dy, _, _ in entries if abs(dy) <= LIM))
        scored = sorted(((coverage(ox, c), c) for c in cands), reverse=True)
        if scored and scored[0][0] > base_cov:
            top = scored[0][0]
            tied = [c for cov, c in scored if cov == top]
            if len(tied) == 1:
                oy = tied[0]; fy = top - base_cov
            else:
                notes.append("y ambiguous %s (cov %d)" % (tied, top))
    nbad = n - coverage(ox, oy)
    # min-bound estimate for still-unknown axes: among samples explained by the
    # known axis, the smallest |other coordinate| bounds the terminal offset
    # (first corner sits at or beyond the terminal along its lead direction).
    xbound = ybound = None
    if ox is None and oy is not None:
        vals = [dx for dx, dy, _, _ in entries if dy == oy and abs(dx) <= 80]
        if vals:
            m = min(vals, key=abs)
            xbound = (m, sum(1 for v in vals if v == m), len(vals))
    if oy is None and ox is not None:
        vals = [dy for dx, dy, _, _ in entries if dx == ox and abs(dy) <= 80]
        if vals:
            m = min(vals, key=abs)
            ybound = (m, sum(1 for v in vals if v == m), len(vals))
    def conf(npins, nforced):
        if npins >= 3: return "high(%dpins)" % npins
        if npins == 2: return "high(2pins)"
        if npins == 1: return "med(1pin)"
        if nforced >= 3: return "med(%dforced)" % nforced
        if nforced == 2: return "med(2forced)"
        if nforced == 1: return "low(1forced)"
        return "unk"
    return dict(ox=ox, oy=oy,
                xconf=conf(npx, fx) if ox is not None else "unk",
                yconf=conf(npy, fy) if oy is not None else "unk",
                xbound=xbound, ybound=ybound,
                notes=notes, nbad=nbad, nadj=n)

def fmt(v):
    return "?" if v is None else ("%+g" % v)

def main():
    nf = 0
    for f in FILES:
        try:
            root = parse_blocks(read_lines(f))
        except Exception as e:
            sys.stderr.write("FAIL %s: %s\n" % (f, e)); continue
        def find_schems(node):
            for ch in node["children"]:
                if ch["name"] == "Schematic":
                    walk_schematic(ch, "", f)
                else:
                    find_schems(ch)
        find_schems(root)
        nf += 1
    sys.stderr.write("parsed %d files\n" % nf)

    sigs = defaultdict(set)
    for key in adj:
        sigs[key[:4]].add(key[4])
    results = {}
    for sig in sorted(sigs, key=lambda s: (s[0], s[3], s[1], s[2])):
        ctype, d, fl, sub = sig
        rows = {}
        for term in sorted(sigs[sig]):
            rows[term] = solve_key(sig + (term,))
        results[repr(sig)] = rows
        print("%s%s | dir=%s flip=%s" % (ctype, (" [%s]" % sub) if sub else "", d, fl))
        for term, r in rows.items():
            line = "   T%-2d = (%s, %s)   x:%s y:%s adj=%d" % (
                term, fmt(r["ox"]), fmt(r["oy"]), r["xconf"], r["yconf"], r["nadj"])
            if r["nbad"]: line += "  UNEXPLAINED=%d" % r["nbad"]
            if r["xbound"]:
                line += "  xbound=%+g(hit %d/%d)" % r["xbound"]
            if r["ybound"]:
                line += "  ybound=%+g(hit %d/%d)" % r["ybound"]
            print(line)
            for nt in r["notes"]: print("        NOTE: %s" % nt)
        print("-" * 90)

    with open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "solved.json"), "w") as f:
        json.dump({k: {t: dict(ox=r["ox"], oy=r["oy"], xc=r["xconf"], yc=r["yconf"],
                               nadj=r["nadj"], nbad=r["nbad"])
                       for t, r in v.items()} for k, v in results.items()}, f, indent=1)

if __name__ == "__main__":
    main()
