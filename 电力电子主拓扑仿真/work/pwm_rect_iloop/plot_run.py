# -*- coding: utf-8 -*-
"""Plot captured PLECS run data (.npz from run_sim.py) for debugging.

Usage: python plot_run.py raw_run_phi+00.0.npz [t_zoom_start t_zoom_end]
"""
import os
import sys

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))


def main():
    path = sys.argv[1]
    if not os.path.isabs(path):
        path = os.path.join(HERE, path)
    d = np.load(path)
    t, vs, i_s, vdc, iref, m = d["t"], d["vs"], d["i_s"], d["vdc"], d["iref"], d["m"]

    t1 = float(sys.argv[2]) if len(sys.argv) > 3 else max(0.0, t[-1] - 0.06)
    t2 = float(sys.argv[3]) if len(sys.argv) > 3 else t[-1]

    fig, axes = plt.subplots(4, 1, figsize=(12, 11), sharex=False)

    ax = axes[0]
    ax.plot(t, vdc, lw=0.8)
    ax.axhline(400, color="r", ls="--", lw=0.8)
    ax.set_ylabel("Vdc [V]")
    ax.set_title(os.path.basename(path))
    ax.grid(True, alpha=0.3)

    zoom = (t >= t1) & (t <= t2)
    ax = axes[1]
    ax.plot(t[zoom], vs[zoom] * 0.05, lw=0.8, label="v_s x0.05")
    ax.plot(t[zoom], i_s[zoom], lw=0.8, label="i_s")
    ax.plot(t[zoom], iref[zoom], lw=0.8, ls="--", label="i_ref")
    ax.set_ylabel("[A] / scaled")
    ax.legend(loc="upper right", fontsize=8)
    ax.grid(True, alpha=0.3)

    ax = axes[2]
    ax.plot(t[zoom], i_s[zoom] - iref[zoom], lw=0.8)
    ax.set_ylabel("i_s - i_ref [A]")
    ax.grid(True, alpha=0.3)

    ax = axes[3]
    ax.plot(t[zoom], m[zoom], lw=0.8)
    ax.set_ylabel("m [-]")
    ax.set_xlabel("t [s]")
    ax.set_ylim(-1.1, 1.1)
    ax.grid(True, alpha=0.3)

    out = os.path.splitext(path)[0] + ".png"
    fig.tight_layout()
    fig.savefig(out, dpi=110)
    print("saved:", out)


if __name__ == "__main__":
    main()
