# -*- coding: utf-8 -*-
"""Final fusion: pool all orientations of each component type into the CANONICAL
(dir=up, flip=off) frame using the empirically fitted transform
   observed = R(dir) @ M(flip) @ canonical
   M(on)=diag(1,-1); R(up)=I, R(down)=-I, R(left)=[[0,1],[-1,0]], R(right)=[[0,-1],[1,0]]
then solve canonical offsets and emit per-orientation tables."""
import sys, os, json
from collections import defaultdict, Counter

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import probe_offsets3 as P

R = {"up": ((1, 0), (0, 1)), "down": ((-1, 0), (0, -1)),
     "left": ((0, 1), (-1, 0)), "right": ((0, -1), (1, 0))}
M = {"off": ((1, 0), (0, 1)), "on": ((1, 0), (0, -1))}

def matmul(a, b):
    return tuple(tuple(sum(a[i][k]*b[k][j] for k in range(2)) for j in range(2))
                 for i in range(2))

def T(d, f):
    return matmul(R[d], M[f])

def apply(m, u, v):
    return (m[0][0]*u + m[0][1]*v, m[1][0]*u + m[1][1]*v)

def inv(m):  # orthogonal with +-1 entries: inverse = transpose
    return ((m[0][0], m[1][0]), (m[0][1], m[1][1]))

def main():
    # ---- collect (reuse P's walkers over its FILES) ----
    for f in P.FILES:
        try:
            root = P.parse_blocks(P.read_lines(f))
        except Exception as e:
            sys.stderr.write("FAIL %s %s\n" % (f, e)); continue
        def find_schems(node):
            for ch in node["children"]:
                if ch["name"] == "Schematic":
                    P.walk_schematic(ch, "", f)
                else:
                    find_schems(ch)
        find_schems(root)
    sys.stderr.write("collected %d terminal groups\n" % len(P.adj))

    # ---- transform all evidence to canonical frame ----
    # canonical pins: ckey=(type,sub,term) -> axis(0=u,1=v) -> Counter(value)
    cpins = defaultdict(lambda: (Counter(), Counter()))
    cdisj = defaultdict(list)          # ckey -> [(du,dv)]
    orients = defaultdict(set)
    for key, entries in P.adj.items():
        ctype, d, fl, sub, term = key
        ckey = (ctype, sub, term)
        orients[(ctype, sub)].add((d, fl))
        m = T(d, fl); mi = inv(m)
        for dx, dy, ev, is_typed in entries:
            du, dv = apply(mi, dx, dy)
            cdisj[ckey].append((du, dv))
        for axis, val, ev in P.typed_pins.get(key, []):
            i = 0 if axis == "x" else 1
            # observed_i = m[i][j]*canon_j  (single nonzero entry)
            j = 0 if m[i][0] != 0 else 1
            cval = m[i][j] * val
            cpins[ckey][j][cval] += 1

    # ---- solve canonical ----
    solved = {}
    for ckey in sorted(set(list(cpins) + list(cdisj))):
        pu, pv = cpins[ckey]
        notes = []
        def maj(cnt, name):
            if not cnt: return None, 0
            best, n = cnt.most_common(1)[0]
            tot = sum(cnt.values())
            if n < tot:
                notes.append("%s votes %s" % (name, dict(cnt)))
            return best, n
        ou, nu = maj(pu, "u")
        ov, nv = maj(pv, "v")
        entries = cdisj.get(ckey, [])
        def coverage(cu, cv):
            return sum(1 for du, dv in entries
                       if (cu is not None and du == cu) or (cv is not None and dv == cv))
        fu = fv = 0
        if ou is None and entries:
            base = coverage(None, ov)
            scored = sorted(((coverage(c, ov), c) for c in
                             set(du for du, dv in entries if abs(du) <= 60)), reverse=True)
            if scored and scored[0][0] > base:
                top = scored[0][0]
                tied = [c for cov, c in scored if cov == top]
                if len(tied) == 1: ou, fu = tied[0], top - base
                else: notes.append("u ambiguous %s" % sorted(tied))
        if ov is None and entries:
            base = coverage(ou, None)
            scored = sorted(((coverage(ou, c), c) for c in
                             set(dv for du, dv in entries if abs(dv) <= 60)), reverse=True)
            if scored and scored[0][0] > base:
                top = scored[0][0]
                tied = [c for cov, c in scored if cov == top]
                if len(tied) == 1: ov, fv = tied[0], top - base
                else: notes.append("v ambiguous %s" % sorted(tied))
        # bound estimate for missing axis
        ubound = vbound = None
        if ou is None and ov is not None:
            vals = [du for du, dv in entries if dv == ov and abs(du) <= 80]
            if vals:
                mn = min(vals, key=abs)
                ubound = (mn, sum(1 for v in vals if v == mn), len(vals))
        if ov is None and ou is not None:
            vals = [dv for du, dv in entries if du == ou and abs(dv) <= 80]
            if vals:
                mn = min(vals, key=abs)
                vbound = (mn, sum(1 for v in vals if v == mn), len(vals))
        unexpl = len(entries) - coverage(ou, ov)
        solved[ckey] = dict(u=ou, v=ov, npin_u=nu, npin_v=nv, forced_u=fu, forced_v=fv,
                            ubound=ubound, vbound=vbound, n=len(entries),
                            unexpl=unexpl, notes=notes)

    # ---- report ----
    def conf(np_, nf):
        if np_ >= 3: return "HIGH(%dp)" % np_
        if np_ == 2: return "high(2p)"
        if np_ == 1: return "med(1p)"
        if nf >= 3: return "med(%df)" % nf
        if nf == 2: return "med(2f)"
        if nf == 1: return "low(1f)"
        return "-"
    def fmtv(val, np_, nf, bound):
        if val is not None:
            return "%+g[%s]" % (val, conf(np_, nf))
        if bound:
            return "?<=%+g(hit%d/%d)" % bound
        return "?"

    bytype = defaultdict(list)
    for (ctype, sub, term), r in solved.items():
        bytype[(ctype, sub)].append((term, r))
    for (ctype, sub) in sorted(bytype):
        terms = sorted(bytype[(ctype, sub)])
        print("%s%s   orientations seen: %s" %
              (ctype, (" [%s]" % sub) if sub else "",
               sorted(orients[(ctype, sub)])))
        for term, r in terms:
            line = "   T%-2d canon=(%s, %s) n=%d" % (
                term, fmtv(r["u"], r["npin_u"], r["forced_u"], r["ubound"]),
                fmtv(r["v"], r["npin_v"], r["forced_v"], r["vbound"]), r["n"])
            if r["unexpl"]: line += " unexpl=%d" % r["unexpl"]
            print(line)
            for nt in r["notes"]: print("        NOTE: %s" % nt)
        print("-" * 90)

    with open(os.path.join(os.path.dirname(os.path.abspath(__file__)),
                           "solved_canonical.json"), "w") as f:
        json.dump({"%s|%s|T%d" % k: {kk: vv for kk, vv in r.items() if kk != "notes"}
                   for k, r in solved.items()}, f, indent=1)

if __name__ == "__main__":
    main()
