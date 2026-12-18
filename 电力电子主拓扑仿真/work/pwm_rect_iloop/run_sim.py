# -*- coding: utf-8 -*-
"""XML-RPC batch runner for the single-phase PWM rectifier current-loop model.

Loads the model in a running PLECS Standalone instance (XML-RPC on port 1080),
runs one simulation per requested power-factor angle phi (overridden via
ModelVars), captures the top-level Output signals, computes steady-state
metrics and writes a CSV table plus per-run .npz raw data.

NOTE: PLECS addresses a model over XML-RPC by its FILE BASE NAME (not the
internal Name field), and the RPC layer garbles non-ASCII strings. If the
.plecs file has a non-ASCII base name, this script automatically copies it to
an ASCII-named shadow file (rpc_shadow.plecs, same directory) and runs that.

Output port order expected from the model:
  1: v_s   grid voltage [V]
  2: i_s   grid current [A] (positive = out of source into bridge)
  3: Vdc   DC bus voltage [V]
  4: i_ref current reference [A]
  5: m     modulation index [-]
"""
import argparse
import math
import os
import socket
import sys
import time
import xmlrpc.client

import numpy as np

PORT = 1080
HERE = os.path.dirname(os.path.abspath(__file__))
F0 = 50.0
VS_RMS = 220.0


def wait_for_server(timeout=90.0):
    t0 = time.time()
    while time.time() - t0 < timeout:
        try:
            with socket.create_connection(("127.0.0.1", PORT), timeout=2):
                return True
        except OSError:
            time.sleep(1.0)
    return False


def connect():
    proxy = xmlrpc.client.ServerProxy("http://127.0.0.1:%d/RPC2" % PORT)
    return proxy.plecs


def to_arrays(result):
    """Normalize the simulate() return struct to (t, sig[n_outputs, n_time])."""
    t = np.asarray(result["Time"], dtype=float)
    v = np.asarray(result["Values"], dtype=float)
    if v.ndim == 1:
        v = v[None, :]
    if v.shape[0] == t.size and v.shape[1] != t.size:
        v = v.T
    return t, v


def resample(t, x, t_start, t_end, dt=2e-5):
    tu = np.arange(t_start, t_end, dt)
    return tu, np.interp(tu, t, x)


def fund_phasor(tu, x, f=F0):
    """Complex phasor of the f-component of x (peak amplitude, angle of sin ref).

    x ~ A*sin(w t + ph)  ->  returns A*exp(j*ph)
    """
    w = 2 * math.pi * f
    s = np.sin(w * tu)
    c = np.cos(w * tu)
    b = 2.0 * np.mean(x * s)   # sin coefficient
    a = 2.0 * np.mean(x * c)   # cos coefficient
    # x = b*sin + a*cos = A*sin(wt + ph), A = hypot, ph = atan2(a, b)
    return complex(b, a)


def thd_percent(tu, x, f=F0, nmax=40):
    """THD of x from FFT over an integer number of cycles."""
    dt = tu[1] - tu[0]
    ncyc = int(round((tu[-1] - tu[0] + dt) * f))
    nsamp = int(round(ncyc / f / dt))
    xw = x[:nsamp]
    X = np.fft.rfft(xw) / nsamp * 2
    freqs = np.fft.rfftfreq(nsamp, dt)
    def mag_at(k):
        idx = int(round(k * f * (nsamp * dt)))
        return abs(X[idx]) if idx < X.size else 0.0
    fund = mag_at(1)
    if fund < 1e-9:
        return float("nan")
    harm = math.sqrt(sum(mag_at(k) ** 2 for k in range(2, nmax + 1)))
    return 100.0 * harm / fund


def metrics(t, sig, t_meas=0.2):
    t_end = t[-1]
    t_start = t_end - t_meas
    tu, vs = resample(t, sig[0], t_start, t_end)
    _, i_s = resample(t, sig[1], t_start, t_end)
    _, vdc = resample(t, sig[2], t_start, t_end)
    _, iref = resample(t, sig[3], t_start, t_end)
    _, mm = resample(t, sig[4], t_start, t_end)

    vdc_mean = float(np.mean(vdc))
    vdc_rip = float(np.max(vdc) - np.min(vdc))
    is_rms = float(np.sqrt(np.mean(i_s ** 2)))
    vs_rms = float(np.sqrt(np.mean(vs ** 2)))
    p = float(np.mean(vs * i_s))
    s = vs_rms * is_rms
    pf = p / s if s > 1e-9 else float("nan")

    V1 = fund_phasor(tu, vs)
    I1 = fund_phasor(tu, i_s)
    # displacement angle: positive = current LAGS voltage
    disp = math.degrees(np.angle(V1) - np.angle(I1))
    disp = (disp + 180.0) % 360.0 - 180.0
    thd = thd_percent(tu, i_s)
    itrack = float(np.sqrt(np.mean((i_s - iref) ** 2)))
    m_max = float(np.max(np.abs(mm)))
    return dict(Vdc_mean=vdc_mean, Vdc_ripple=vdc_rip, Is_rms=is_rms,
                Vs_rms=vs_rms, P_W=p, S_VA=s, PF=pf, disp_deg=disp,
                THD_pct=thd, i_track_rms=itrack, m_abs_max=m_max)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--file", required=True, help="full path to .plecs file")
    ap.add_argument("--name", default=None,
                    help="model name for RPC (default: file base name; "
                         "non-ASCII base names get an ASCII shadow copy)")
    ap.add_argument("--phi", type=float, nargs="+", default=[0.0],
                    help="power-factor angles in degrees (positive = lagging)")
    ap.add_argument("--vars", default="", help="extra ModelVars, e.g. 'Kp_i=40;Kr_i=2000'")
    ap.add_argument("--tag", default="run", help="output file tag")
    ap.add_argument("--tmeas", type=float, default=0.2)
    args = ap.parse_args()

    if not wait_for_server():
        print("ERROR: PLECS XML-RPC server not reachable on port %d" % PORT)
        sys.exit(2)

    model_file = os.path.abspath(args.file)
    name = args.name
    if name is None:
        base = os.path.splitext(os.path.basename(model_file))[0]
        if base.isascii():
            name = base
        else:
            import shutil
            shadow = os.path.join(HERE, "rpc_shadow.plecs")
            shutil.copyfile(model_file, shadow)
            print("non-ASCII file name -> using shadow copy:", shadow)
            model_file = shadow
            name = "rpc_shadow"

    plecs = connect()
    plecs.load(model_file.replace("\\", "/"))

    extra = {}
    if args.vars:
        for kv in args.vars.split(";"):
            if kv.strip():
                k, v = kv.split("=")
                extra[k.strip()] = float(v)

    rows = []
    for phi in args.phi:
        mv = dict(extra)
        mv["phi_pf_deg"] = float(phi)
        opts = {"ModelVars": mv}
        t0 = time.time()
        result = plecs.simulate(name, opts)
        wall = time.time() - t0
        t, sig = to_arrays(result)
        m = metrics(t, sig, t_meas=args.tmeas)
        m["phi_deg"] = phi
        m["wall_s"] = round(wall, 1)
        m["n_pts"] = t.size
        rows.append(m)
        np.savez_compressed(os.path.join(HERE, "raw_%s_phi%+05.1f.npz" % (args.tag, phi)),
                            t=t, vs=sig[0], i_s=sig[1], vdc=sig[2], iref=sig[3], m=sig[4])
        print("phi=%+6.1f  Vdc=%7.2f (rip %5.2f)  Is=%6.2f A  P=%7.1f W  PF=%+6.4f  "
              "disp=%+7.2f deg  THD=%5.2f%%  itrk=%5.2f  |m|max=%4.2f  [%din, %.1fs]"
              % (phi, m["Vdc_mean"], m["Vdc_ripple"], m["Is_rms"], m["P_W"], m["PF"],
                 m["disp_deg"], m["THD_pct"], m["i_track_rms"], m["m_abs_max"],
                 t.size, wall))

    import csv
    cols = ["phi_deg", "Vdc_mean", "Vdc_ripple", "Is_rms", "Vs_rms", "P_W", "S_VA",
            "PF", "disp_deg", "THD_pct", "i_track_rms", "m_abs_max", "wall_s", "n_pts"]
    out = os.path.join(HERE, "results_%s.csv" % args.tag)
    with open(out, "w", newline="") as fh:
        w = csv.DictWriter(fh, fieldnames=cols)
        w.writeheader()
        for r in rows:
            w.writerow({k: r.get(k) for k in cols})
    print("saved:", out)


if __name__ == "__main__":
    main()
