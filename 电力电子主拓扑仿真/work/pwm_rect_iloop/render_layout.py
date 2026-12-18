# -*- coding: utf-8 -*-
"""Geometric preview of a generated .plecs schematic: parses components +
connections and draws icon boxes and wire polylines (using the solved terminal
offsets) so layout defects (diagonals, overlaps, crossings) are visible
without opening PLECS."""
import os
import re
import sys

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import Rectangle

HERE = os.path.dirname(os.path.abspath(__file__))

# icon half-sizes (w, h) per type (approximate, for overlap checking)
SIZE = {
    "MosfetWithDiode": (20, 20), "ACVoltageSource": (15, 20), "Ammeter": (15, 15),
    "Inductor": (20, 10), "Capacitor": (10, 20), "Resistor": (10, 20),
    "Voltmeter": (15, 15), "Constant": (20, 10), "Sum": (10, 10),
    "Gain": (20, 15), "Integrator": (20, 15), "Saturation": (15, 15),
    "SineGenerator": (20, 20), "Product": (10, 10), "TransferFunction": (30, 15),
    "TriangleGenerator": (20, 20), "RelationalOperator": (20, 15),
    "LogicalOperator": (20, 15), "Goto": (20, 10), "From": (20, 10),
    "SignalMux": (5, 25), "Output": (15, 10), "Scope": (15, 15),
    "Reference": (15, 15), "Display": (31, 11),
}

# terminal offsets (type, direction, flipped) -> {term: (dx, dy)}
OFFS = {
    ("MosfetWithDiode", "up", "off"): {1: (0, -20), 2: (0, 20), 3: (-35, 0)},
    ("ACVoltageSource", "down", "on"): {1: (0, -20), 2: (0, 20)},
    ("Inductor", "left", "off"): {1: (-20, 0), 2: (20, 0)},
    ("Capacitor", "down", "on"): {1: (0, -20), 2: (0, 20)},
    ("Resistor", "up", "off"): {1: (0, -20), 2: (0, 20)},
    ("Voltmeter", "up", "off"): {1: (0, -20), 2: (0, 20), 3: (15, 0)},
    ("Ammeter", "left", "off"): {1: (-20, 0), 2: (20, 0), 3: (0, -15)},
    ("Constant", "right", "off"): {1: (25, 0)},
    ("Sum", "up", "off"): {1: (20, 0), 2: (-30, -5), 3: (-30, 5)},
    ("Gain", "right", "off"): {1: (-30, 0), 2: (20, 0)},
    ("Integrator", "right", "off"): {1: (-40, 0), 2: (20, 0)},
    ("Saturation", "right", "off"): {1: (-30, 0), 2: (20, 0)},
    ("SineGenerator", "right", "off"): {1: (40, 0)},
    ("Product", "up", "off"): {1: (25, 0), 2: (-30, -5), 3: (-30, 5)},
    ("TransferFunction", "right", "off"): {1: (-35, 0), 2: (35, 0)},
    ("TriangleGenerator", "right", "off"): {1: (25, 0)},
    ("RelationalOperator", "right", "off"): {1: (-30, -5), 2: (-30, 5), 3: (20, 0)},
    ("LogicalOperator", "up", "off"): {1: (25, 0), 2: (-30, 0)},
    ("Goto", "right", "off"): {1: (-20, 0)},
    ("Goto", "down", "off"): {1: (0, -20)},
    ("From", "right", "off"): {1: (10, 0)},
    ("SignalMux", "right", "off"): {},   # width-dependent, filled at runtime
    ("Output", "right", "off"): {1: (-30, 0)},
    ("Scope", "up", "off"): {1: (-30, 0)},
    ("Reference", "up", "off"): {1: (-15, 0), 2: (19, 0)},
    ("Display", "up", "off"): {1: (-36, 0)},
}


def parse(path):
    text = open(path, encoding="utf-8").read()
    comps = {}
    for m in re.finditer(
            r'Component \{\s*Type\s+(\w+)\s*(?:SrcComponent\s+"[^"]*"\s*)?'
            r'Name\s+"([^"]*)"\s*Show\s+\w+\s*Position\s+\[(-?\d+), (-?\d+)\]\s*'
            r'Direction\s+(\w+)\s*Flipped\s+(\w+)', text):
        ctype, name, x, y, d, f = m.groups()
        comps[name] = dict(type=ctype, pos=(int(x), int(y)), dir=d, flip=f)
        wm = re.search(r'Variable\s+"Width"\s*Value\s+"(\d+)"',
                       text[m.end():m.end() + 1500])
        if ctype == "SignalMux" and wm:
            comps[name]["width"] = int(wm.group(1))
    conns = []
    for m in re.finditer(r'Connection \{(.*?)\n    \}', text, re.S):
        body = m.group(1)
        src = re.search(r'SrcComponent\s+"([^"]*)"\s*SrcTerminal\s+(\d+)', body)
        top_pts = re.search(r'SrcTerminal\s+\d+\s*Points\s+\[([^\]]*)\]', body)
        entry = dict(src=(src.group(1), int(src.group(2))),
                     points=pts_parse(top_pts.group(1)) if top_pts else [],
                     branches=[], sig="Signal" in body[:30])
        if "Branch {" in body:
            for bm in re.finditer(
                    r'Branch \{\s*(?:Points\s+\[([^\]]*)\]\s*)?'
                    r'DstComponent\s+"([^"]*)"\s*DstTerminal\s+(\d+)', body):
                entry["branches"].append(
                    (pts_parse(bm.group(1)) if bm.group(1) else [],
                     bm.group(2), int(bm.group(3))))
        else:
            dm = re.search(r'DstComponent\s+"([^"]*)"\s*DstTerminal\s+(\d+)', body)
            entry["dst"] = (dm.group(1), int(dm.group(2)))
        conns.append(entry)
    return comps, conns


def pts_parse(s):
    nums = [int(v) for v in re.findall(r'-?\d+', s)]
    return list(zip(nums[0::2], nums[1::2]))


def term_pos(comps, name, term):
    c = comps[name]
    key = (c["type"], c["dir"], c["flip"])
    off = OFFS.get(key, {})
    if c["type"] == "SignalMux":
        wdt = c.get("width", 2)
        off = {1: (10, 0)}
        for k in range(wdt):
            off[k + 2] = (-15, (k - (wdt - 1) / 2.0) * 10)
    o = off.get(term)
    if o is None:
        return c["pos"], False
    return (c["pos"][0] + o[0], c["pos"][1] + o[1]), True


def main():
    path = sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, "PWM_Rect_CC.plecs")
    comps, conns = parse(path)
    fig, ax = plt.subplots(figsize=(16, 11))
    diag = []
    for name, c in comps.items():
        w, h = SIZE.get(c["type"], (15, 15))
        if c["dir"] in ("left", "right") and c["type"] in ("Capacitor", "Resistor"):
            w, h = h, w
        x, y = c["pos"]
        ax.add_patch(Rectangle((x - w, y - h), 2 * w, 2 * h, fill=False,
                               ec="tab:blue", lw=0.8))
        ax.text(x, y, name, fontsize=5.5, ha="center", va="center")
    for e in conns:
        color = "tab:green" if e["sig"] else "black"
        s, ok = term_pos(comps, *e["src"])
        base = [s] + e["points"]
        if e["branches"]:
            for bp, bd, bt in e["branches"]:
                d, ok2 = term_pos(comps, bd, bt)
                poly = base + bp + [d]
                draw(ax, poly, color, diag, e, bd)
        else:
            d, ok2 = term_pos(comps, *e["dst"])
            poly = base + [d]
            draw(ax, poly, color, diag, e, e["dst"][0])
    ax.set_xlim(0, 1100)
    ax.set_ylim(720, 20)
    ax.set_aspect("equal")
    ax.grid(True, alpha=0.15)
    ax.set_title(os.path.basename(path))
    out = os.path.splitext(path)[0] + "_layout.png"
    fig.tight_layout()
    fig.savefig(out, dpi=130)
    print("saved:", out)
    if diag:
        print("NON-ORTHOGONAL segments (>5px on both axes):")
        for d in diag:
            print("  ", d)
    else:
        print("all wire segments orthogonal (within 5px stub tolerance)")

    # --- icon-icon overlap check ---
    names = list(comps)
    bad = 0
    for i, a in enumerate(names):
        ca = comps[a]
        wa, ha = SIZE.get(ca["type"], (15, 15))
        for b in names[i + 1:]:
            cb = comps[b]
            wb, hb = SIZE.get(cb["type"], (15, 15))
            dx = abs(ca["pos"][0] - cb["pos"][0])
            dy = abs(ca["pos"][1] - cb["pos"][1])
            ox = (wa + wb) - dx
            oy = (ha + hb) - dy
            if ox > 2 and oy > 2:
                print("ICON OVERLAP: %s <-> %s (by %dx%d px)" % (a, b, ox, oy))
                bad += 1
    if not bad:
        print("no icon overlaps")

    # --- wire-through-icon check ---
    hits = 0
    for e in conns:
        ends = {e["src"][0]}
        targets = ([b[1] for b in e["branches"]] if e["branches"]
                   else [e["dst"][0]])
        ends.update(targets)
        s, _ = term_pos(comps, *e["src"])
        base = [s] + e["points"]
        polys = []
        if e["branches"]:
            for bp, bd, bt in e["branches"]:
                d, _ = term_pos(comps, bd, bt)
                polys.append(base + bp + [d])
        else:
            d, _ = term_pos(comps, *e["dst"])
            polys.append(base + [d])
        for poly in polys:
            for (x1, y1), (x2, y2) in zip(poly[:-1], poly[1:]):
                for name, c in comps.items():
                    if name in ends:
                        continue
                    w2, h2 = SIZE.get(c["type"], (15, 15))
                    cx, cy = c["pos"]
                    lo_x, hi_x = min(x1, x2), max(x1, x2)
                    lo_y, hi_y = min(y1, y2), max(y1, y2)
                    if (lo_x < cx + w2 - 2 and hi_x > cx - w2 + 2 and
                            lo_y < cy + h2 - 2 and hi_y > cy - h2 + 2):
                        print("WIRE THROUGH ICON: %s->%s segment (%d,%d)-(%d,%d)"
                              " crosses %s" % (e["src"][0], "/".join(targets),
                                               x1, y1, x2, y2, name))
                        hits += 1
    if not hits:
        print("no wire-through-icon violations")


def draw(ax, poly, color, diag, e, dstname):
    for (x1, y1), (x2, y2) in zip(poly[:-1], poly[1:]):
        ax.plot([x1, x2], [y1, y2], color=color, lw=0.9)
        if abs(x1 - x2) > 5 and abs(y1 - y2) > 5:
            diag.append("%s -> %s: (%d,%d)-(%d,%d)" %
                        (e["src"][0], dstname, x1, y1, x2, y2))


if __name__ == "__main__":
    main()
