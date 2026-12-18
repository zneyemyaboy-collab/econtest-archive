# -*- coding: utf-8 -*-
"""Fit the (Direction, Flipped) -> dihedral transform using Subsystem components,
whose exact terminal offsets are DECLARED in canonical frame via Terminal blocks.
Then score how well the geometric solver's evidence matches ground truth."""
import base64, re, sys, os, glob
from collections import defaultdict, Counter

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from probe_offsets3 import (read_lines, parse_blocks, get, parse_name, parse_points,
                            FILES)

# dihedral transforms: name -> fn (u,v)->(x,y)
TRANSFORMS = {
    "id":       lambda u, v: (u, v),
    "mx":       lambda u, v: (-u, v),      # mirror x
    "my":       lambda u, v: (u, -v),      # mirror y
    "rot180":   lambda u, v: (-u, -v),
    "swap":     lambda u, v: (v, u),
    "rotcw":    lambda u, v: (-v, u),      # 90 deg clockwise on screen (y down)
    "rotccw":   lambda u, v: (v, -u),
    "swapneg":  lambda u, v: (-v, -u),
}

# per-instance data: inst_key=(file,scope,name) -> dict(decl=[(u,v)...], dir, flip)
instances = {}
# adjacency constraints per instance: [(term, kind, axis_or_None, dx, dy, ev)]
inst_adj = defaultdict(list)

SUBSYS_TYPES = {"Subsystem", "ConfigurableSubsystem"}

def walk_schematic(schem, scope, fname):
    comps = {}
    conns = [ch for ch in schem["children"] if ch["name"] == "Connection"]
    for ch in schem["children"]:
        if ch["name"] != "Component": continue
        ctype = get(ch, "Type")
        nm = parse_name(get(ch, "Name"))
        pos = get(ch, "Position")
        if pos is None or nm is None: continue
        px, py = parse_points(pos)[0]
        decl = []
        for sub in ch["children"]:
            if sub["name"] == "Terminal":
                tp = get(sub, "Position")
                if tp: decl.append(tuple(parse_points(tp)[0]))
        comps[nm] = dict(type=ctype, x=px, y=py, dir=get(ch, "Direction", "up"),
                         flip=get(ch, "Flipped", "off"), name=nm)
        if ctype in SUBSYS_TYPES and decl:
            ik = (os.path.basename(fname), scope, nm)
            instances[ik] = dict(decl=decl, dir=comps[nm]["dir"], flip=comps[nm]["flip"])
            comps[nm]["ik"] = ik
        def find_schem(node):
            for sub in node["children"]:
                if sub["name"] == "Schematic":
                    walk_schematic(sub, scope + "/" + nm, fname)
                else:
                    find_schem(sub)
        find_schem(ch)
    for cn in conns:
        handle_connection(cn, comps, scope, fname)

def add_sample(c, term, v1, v2, ev):
    if "ik" not in c: return
    dx, dy = v1[0]-c["x"], v1[1]-c["y"]
    if v2 is None or v1 == v2:
        inst_adj[c["ik"]].append((int(term), "disj", None, dx, dy, ev))
    elif v2[0] == v1[0] and v2[1] != v1[1]:
        inst_adj[c["ik"]].append((int(term), "pin", "y", dx, dy, ev))
    elif v2[1] == v1[1] and v2[0] != v1[0]:
        inst_adj[c["ik"]].append((int(term), "pin", "x", dx, dy, ev))
    else:
        inst_adj[c["ik"]].append((int(term), "disj", None, dx, dy, ev))

def handle_connection(conn, comps, scope, fname):
    src = parse_name(get(conn, "SrcComponent")); sterm = get(conn, "SrcTerminal")
    dst = parse_name(get(conn, "DstComponent")); dterm = get(conn, "DstTerminal")
    pv = get(conn, "Points")
    pts = parse_points(pv) if pv else []
    brs = [b for b in conn["children"] if b["name"] == "Branch"]
    scomp = comps.get(src); dcomp = comps.get(dst) if dst else None
    base = os.path.basename(fname)
    if scomp and pts:
        add_sample(scomp, sterm, pts[0], pts[1] if len(pts) >= 2 else None,
                   "%s %s.T%s src" % (base, src, sterm))
    if dcomp and pts:
        add_sample(dcomp, dterm, pts[-1], pts[-2] if len(pts) >= 2 else None,
                   "%s %s.T%s dst" % (base, dst, dterm))
    anchor2 = (pts[-2] if len(pts) >= 2 else None)
    anchor = (pts[-1] if pts else None)
    for br in brs:
        handle_branch(br, anchor, anchor2, comps, base)

def handle_branch(br, anchor, anchor2, comps, base):
    pv = get(br, "Points")
    pts = parse_points(pv) if pv else []
    chain = ([anchor2] if anchor2 else []) + ([anchor] if anchor else []) + pts
    dst = parse_name(get(br, "DstComponent")); dterm = get(br, "DstTerminal")
    dcomp = comps.get(dst) if dst else None
    if dcomp and chain:
        if pts and len(chain) >= 2:
            add_sample(dcomp, dterm, chain[-1], chain[-2], "%s %s.T%s br" % (base, dst, dterm))
        else:
            add_sample(dcomp, dterm, chain[-1], None, "%s %s.T%s brnode" % (base, dst, dterm))
    na = chain[-1] if chain else None
    na2 = chain[-2] if len(chain) >= 2 else None
    for sub in br["children"]:
        if sub["name"] == "Branch":
            handle_branch(sub, na, na2, comps, base)

def main():
    for f in FILES:
        try:
            root = parse_blocks(read_lines(f))
        except Exception as e:
            sys.stderr.write("FAIL %s %s\n" % (f, e)); continue
        def find_schems(node):
            for ch in node["children"]:
                if ch["name"] == "Schematic":
                    walk_schematic(ch, "", f)
                else:
                    find_schems(ch)
        find_schems(root)
    sys.stderr.write("instances with declared terminals: %d, with adj: %d\n" %
                     (len(instances), len(inst_adj)))

    # score transforms per (dir, flip)
    score = defaultdict(lambda: defaultdict(lambda: [0, 0]))  # (dir,flip) -> tf -> [ok, bad]
    detail_bad = defaultdict(list)
    for ik, inst in instances.items():
        adjs = inst_adj.get(ik)
        if not adjs: continue
        key = (inst["dir"], inst["flip"])
        for tfname, tf in TRANSFORMS.items():
            for term, kind, axis, dx, dy, ev in adjs:
                if term > len(inst["decl"]):
                    continue
                u, v = inst["decl"][term-1]
                tx, ty = tf(u, v)
                if kind == "pin":
                    ok = (axis == "x" and dx == tx) or (axis == "y" and dy == ty)
                else:
                    ok = (dx == tx) or (dy == ty)
                score[key][tfname][0 if ok else 1] += 1
                if not ok and tfname == "id":
                    detail_bad[key].append((ik, term, kind, axis, dx, dy, (u, v)))
    for key in sorted(score):
        print("dir=%s flip=%s:" % key)
        ranked = sorted(score[key].items(), key=lambda kv: (-kv[1][0], kv[1][1]))
        for tfname, (ok, bad) in ranked:
            print("   %-8s ok=%-4d bad=%d" % (tfname, ok, bad))
        print()

if __name__ == "__main__":
    main()
