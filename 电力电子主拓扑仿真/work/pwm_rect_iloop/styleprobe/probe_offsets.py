# -*- coding: utf-8 -*-
"""Derive PLECS terminal pixel offsets from GUI-authored .plecs files.

Method: each Connection polyline starts at the source terminal's absolute
position and ends at the destination terminal's. GUI wires are orthogonal,
so the vertex adjacent to a terminal shares x or y with the terminal's
absolute position (Position + offset).  Each (terminal, adjacent-vertex)
pair gives one sample: dx = vx - Px, dy = vy - Py, and the true offset
(ox, oy) satisfies dx == ox  OR  dy == oy.
Solve per (Type, Direction, Flipped[, subtype]) by candidate enumeration.
"""
import base64, re, sys, os, json
from collections import defaultdict

FILES = [
    r"C:\Users\liaoliusheng\Desktop\电力电子主拓扑仿真\单相整流器.plecs",
    r"C:\Users\liaoliusheng\Desktop\电力电子主拓扑仿真\单相有源电力滤波装置6.plecs",
    r"C:\Users\liaoliusheng\Desktop\电力电子主拓扑仿真\单项逆变PR闭环控制.plecs",
    r"C:\Users\liaoliusheng\Desktop\电力电子主拓扑仿真\三相逆变PR控制.plecs",
    r"C:\Users\liaoliusheng\Desktop\电力电子主拓扑仿真\buck电路闭环控制.plecs",
    r"C:\Users\liaoliusheng\Desktop\电力电子主拓扑仿真\boost电路闭环控制.plecs",
    r"C:\Plexim Plecs 4.8.2\PLECS 4.8 (64 bit)\demos\buck_converter_with_voltage_controls\buck_converter_with_voltage_controls.plecs",
]

# ---------------- line-level tokenizer -> nested block tree ----------------

def read_lines(path):
    with open(path, "rb") as f:
        data = f.read()
    text = data.decode("latin-1")
    raw = text.split("\n")
    # join multi-line bracket lists  Key [ .... \n .... ]
    lines = []
    buf = None
    for ln in raw:
        if buf is not None:
            buf += " " + ln.strip()
            if buf.count("[") <= buf.count("]"):
                lines.append(buf); buf = None
            continue
        s = ln.rstrip("\r")
        if s.count("[") > s.count("]"):
            buf = s
            continue
        lines.append(s)
    if buf is not None:
        lines.append(buf)
    return lines

def parse_blocks(lines):
    """Return nested tree: node = dict(name, entries=[(key, valstring)], children=[node])"""
    root = {"name": "ROOT", "entries": [], "children": []}
    stack = [root]
    for ln in lines:
        s = ln.strip()
        if not s:
            continue
        if s.startswith('"'):           # continuation of a multi-line string
            continue
        if s == "}":
            if len(stack) > 1:
                stack.pop()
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
        # else stray token, ignore
    return root

def get(node, key, default=None):
    for k, v in node["entries"]:
        if k == key:
            return v
    return default

def parse_name(val):
    if val is None:
        return None
    val = val.strip()
    if val.startswith("base64"):
        b64 = re.search(r'"([^"]*)"', val).group(1)
        return "b64:" + base64.b64decode(b64).decode("utf-8", "replace")
    m = re.match(r'^"(.*)"$', val, re.S)
    return m.group(1) if m else val

def parse_points(val):
    # "[155, 470; 155, 485]"
    inner = val.strip()
    m = re.match(r"^\[(.*)\]$", inner, re.S)
    if not m:
        return []
    pts = []
    for pair in m.group(1).split(";"):
        pair = pair.strip()
        if not pair:
            continue
        xs = [p.strip() for p in pair.split(",")]
        pts.append((float(xs[0]), float(xs[1])))
    return pts

# ---------------- schematic walk ----------------

samples = defaultdict(list)   # key=(type, dir, flip, subtype, term) -> [(dx,dy,evidence)]
direct_pairs = []             # (srcinfo, dstinfo, evidence) with no Points at all
comp_registry = []            # for validation: (file, scope, name)->comp dict

SUBTYPE_PARAMS = {
    "Sum": ["IconShape", "Inputs"],
    "SignalMux": ["Width"],
    "SignalDemux": ["Width"],
    "Product": ["Inputs"],
    "LogicalOperator": ["Operator", "Inputs"],
}

def comp_subtype(ctype, params, frame):
    bits = []
    for p in SUBTYPE_PARAMS.get(ctype, []):
        if p in params:
            bits.append("%s=%s" % (p, params[p]))
    if frame:
        bits.append("Frame=%s" % frame)
    return ",".join(bits)

def walk_schematic(schem, scope, fname):
    comps = {}
    for ch in schem["children"]:
        if ch["name"] == "Component":
            ctype = get(ch, "Type")
            nm = parse_name(get(ch, "Name"))
            pos = get(ch, "Position")
            if pos is None or nm is None:
                continue
            px, py = parse_points(pos)[0]
            params = {}
            for sub in ch["children"]:
                if sub["name"] == "Parameter":
                    var = parse_name(get(sub, "Variable"))
                    val = get(sub, "Value")
                    params[var] = (val or "").strip('"')
            frame = get(ch, "Frame")
            frame = re.sub(r"\s+", "", frame) if frame else None
            comps[nm] = dict(type=ctype, x=px, y=py,
                             dir=get(ch, "Direction", "up"),
                             flip=get(ch, "Flipped", "off"),
                             sub=comp_subtype(ctype, params, frame),
                             name=nm)
            # nested subsystem schematic
            for sub in ch["children"]:
                if sub["name"] == "Schematic":
                    walk_schematic(sub, scope + "/" + nm, fname)
    # connections
    for ch in schem["children"]:
        if ch["name"] == "Connection":
            handle_connection(ch, comps, scope, fname)

def add_sample(comp, term, vx, vy, ev):
    key = (comp["type"], comp["dir"], comp["flip"], comp["sub"], int(term))
    dx = vx - comp["x"]
    dy = vy - comp["y"]
    samples[key].append((dx, dy, ev))

def handle_connection(conn, comps, scope, fname):
    src = parse_name(get(conn, "SrcComponent"))
    sterm = get(conn, "SrcTerminal")
    pts_val = get(conn, "Points")
    pts = parse_points(pts_val) if pts_val else []
    scomp = comps.get(src)
    ev = "%s%s: %s.T%s" % (os.path.basename(fname), scope, src, sterm)
    if scomp and pts:
        add_sample(scomp, sterm, pts[0][0], pts[0][1], ev + " ->firstPt")
    dst = parse_name(get(conn, "DstComponent"))
    if dst is not None:
        dterm = get(conn, "DstTerminal")
        dcomp = comps.get(dst)
        if dcomp:
            if pts:
                add_sample(dcomp, dterm, pts[-1][0], pts[-1][1],
                           ev + " ->%s.T%s lastPt" % (dst, dterm))
            elif scomp:
                direct_pairs.append((scomp, int(sterm), dcomp, int(dterm),
                                     "%s%s %s.T%s--%s.T%s" % (os.path.basename(fname), scope, src, sterm, dst, dterm)))
    anchor = pts[-1] if pts else None
    for br in conn["children"]:
        if br["name"] == "Branch":
            handle_branch(br, anchor, comps, scope, fname, ev)

def handle_branch(br, anchor, comps, scope, fname, ev):
    pv = get(br, "Points")
    pts = parse_points(pv) if pv else []
    last = pts[-1] if pts else anchor
    dst = parse_name(get(br, "DstComponent"))
    if dst is not None:
        dterm = get(br, "DstTerminal")
        dcomp = comps.get(dst)
        if dcomp and last is not None:
            add_sample(dcomp, dterm, last[0], last[1],
                       ev + " br->%s.T%s" % (dst, dterm))
    for sub in br["children"]:
        if sub["name"] == "Branch":
            handle_branch(sub, last, comps, scope, fname, ev)

# ---------------- solve ----------------

def solve(entries):
    """entries: [(dx,dy,ev)] -> (ox, oy, n_x_evid, n_y_evid, contradictions)
    candidate enumeration: pick (ox,oy) from plausible values maximizing
    coverage, requiring every sample matched on at least one axis."""
    dxs = [e[0] for e in entries]; dys = [e[1] for e in entries]
    LIM = 60
    cand_x = sorted(set(v for v in dxs if abs(v) <= LIM)) + [None]
    cand_y = sorted(set(v for v in dys if abs(v) <= LIM)) + [None]
    best = None
    for ox in cand_x:
        for oy in cand_y:
            cover = unexpl = 0
            nx = ny = 0
            for dx, dy, _ in entries:
                mx = (ox is not None and dx == ox)
                my = (oy is not None and dy == oy)
                if mx or my:
                    cover += 1
                    if mx and not my: nx += 1
                    elif my and not mx: ny += 1
                    else: nx += 1; ny += 1
                else:
                    unexpl += 1
            # prefer full coverage, then fewer used axes? prefer balanced evidence,
            # then smaller |offset|
            used = (0 if ox is None else 1) + (0 if oy is None else 1)
            score = (cover, -unexpl, min(nx, ny), -used,
                     -(abs(ox or 0) + abs(oy or 0)))
            if best is None or score > best[0]:
                best = (score, ox, oy, nx, ny)
    _, ox, oy, nx, ny = best
    contradictions = [e for e in entries
                      if not ((ox is not None and e[0] == ox) or
                              (oy is not None and e[1] == oy))]
    # determinedness: an axis is only pinned if some sample REQUIRED it
    x_needed = any((oy is None or dy != oy) for dx, dy, _ in entries
                   if ox is not None and dx == ox)
    y_needed = any((ox is None or dx != ox) for dx, dy, _ in entries
                   if oy is not None and dy == oy)
    if ox is not None and not x_needed and nx == 0:
        ox = None
    if oy is not None and not y_needed and ny == 0:
        oy = None
    return ox, oy, nx, ny, contradictions

def fmt(v):
    if v is None:
        return "?"
    s = "%+g" % v
    return s

def main():
    for f in FILES:
        lines = read_lines(f)
        root = parse_blocks(lines)
        # find Plecs { Schematic { ... } }
        def find_schems(node, scope):
            for ch in node["children"]:
                if ch["name"] == "Schematic":
                    walk_schematic(ch, scope, f)
                elif ch["name"] in ("Plecs",):
                    find_schems(ch, scope)
        find_schems(root, "")
        sys.stderr.write("parsed %s\n" % f)

    # group by component signature
    groups = defaultdict(dict)
    for (ctype, d, fl, sub, term), entries in samples.items():
        groups[(ctype, d, fl, sub)][term] = entries

    out = []
    for sig in sorted(groups, key=lambda s: (s[0], s[1], s[2], s[3])):
        ctype, d, fl, sub = sig
        row = {"type": ctype + ((" [" + sub + "]") if sub else ""),
               "direction": d, "flipped": fl, "terms": {}, "contra": []}
        for term in sorted(groups[sig]):
            entries = groups[sig][term]
            ox, oy, nx, ny, contra = solve(entries)
            row["terms"][term] = (ox, oy, nx, ny, len(entries),
                                  [e[2] for e in entries[:3]])
            for c in contra:
                row["contra"].append("T%d dx=%g dy=%g %s" % (term, c[0], c[1], c[2]))
        out.append(row)

    print("=" * 100)
    for row in out:
        print("%s | dir=%s flip=%s" % (row["type"], row["direction"], row["flipped"]))
        for term, (ox, oy, nx, ny, n, evs) in sorted(row["terms"].items()):
            print("   T%-2d = (%s, %s)   [x-evid %d, y-evid %d, samples %d]" %
                  (term, fmt(ox), fmt(oy), nx, ny, n))
            for e in evs:
                print("        e.g. %s" % e)
        for c in row["contra"]:
            print("   !! CONTRADICTION: %s" % c)
        print("-" * 100)

    # ---- validation with direct (no-Points) connections ----
    print("\nDIRECT src--dst straight connections (validation / extra constraints):")
    solved = {}
    for row in out:
        pass
    # rebuild solved offset map keyed by full sig+term
    solved = {}
    for sig in groups:
        for term in groups[sig]:
            ox, oy, nx, ny, contra = solve(groups[sig][term])
            solved[sig + (term,)] = (ox, oy)
    ok = bad = unk = 0
    for scomp, st, dcomp, dt, ev in direct_pairs:
        skey = (scomp["type"], scomp["dir"], scomp["flip"], scomp["sub"], st)
        dkey = (dcomp["type"], dcomp["dir"], dcomp["flip"], dcomp["sub"], dt)
        so = solved.get(skey); do = solved.get(dkey)
        if not so or not do or None in so or None in do:
            unk += 1
            continue
        sx, sy = scomp["x"] + so[0], scomp["y"] + so[1]
        dx_, dy_ = dcomp["x"] + do[0], dcomp["y"] + do[1]
        if sx == dx_ or sy == dy_:
            ok += 1
        else:
            bad += 1
            print("  MISALIGNED %s : src(%g,%g) dst(%g,%g)" % (ev, sx, sy, dx_, dy_))
    print("  direct connections: %d orthogonal-consistent, %d misaligned, %d skipped (unsolved offsets)" %
          (ok, bad, unk))

if __name__ == "__main__":
    main()
