# -*- coding: utf-8 -*-
"""
Independent numeric answer key: single-phase PWM boost rectifier (average model)
with voltage outer loop (PI, anti-windup) + current inner loop (P + ideal resonant)
+ adjustable power-factor angle phi.

Plant (average model, no switching):
    v_s(t) = 220*sqrt(2)*sin(2*pi*50*t)
    L*di/dt = v_s - v_conv,     L = 10 mH,  i = grid current into bridge
    C*dVdc/dt = (v_conv*i)/Vdc - Vdc/R,   C = 5 mF, R = 60 ohm  (lossless bridge)
    v_conv = m*Vdc, m saturated to [-1, 1]

Control (continuous):
    Outer: e_v = 400 - Vdc; I_m = sat(Kp_v*e_v + Ki_v*int(e_v), +/-50)
           anti-windup: conditional integration + clamp so Ki_v*int within +/-50
    i_ref = I_m*sin(2*pi*50*t - phi)   (phi>0 -> current lags -> PF=cos(phi))
    Inner: e_i = i_ref - i; resonant states x, xd:
           x' = xd; xd' = e_i - w0^2*x;  r = Kr_i*xd
           u = Kp_i*e_i + r
    Modulation: m = sat((v_s - u)/400, -1, 1)

Integration: RK4, dt = 1e-5 s, t_end = 1.2 s. Metrics over last 0.2 s (10 cycles).
"""

import math
import os
import csv
import numpy as np

# ----------------------------- parameters ------------------------------------
F0 = 50.0
W0 = 2 * math.pi * F0
VS_RMS = 220.0
VS_PK = VS_RMS * math.sqrt(2)
L = 10e-3
C = 5e-3
R = 60.0
VDC_REF = 400.0
VDC0 = 311.0

# controller gains
KP_V = 0.4
KI_V = 4.0
IM_LIM = 50.0
KP_I = 60.0
KR_I = 4000.0

DT = 1e-5
T_END = 1.2
N_STEPS = int(round(T_END / DT))
T_METRIC = 0.2                      # metric window = last 0.2 s (10 cycles)
N_METRIC = int(round(T_METRIC / DT))

OUTDIR = os.path.dirname(os.path.abspath(__file__))


# ----------------------------- dynamics --------------------------------------
def deriv(t, s, phi):
    """State s = [i, Vdc, int_ev, x, xd]. Returns ds/dt."""
    i, vdc, int_ev, x, xd = s

    vs = VS_PK * math.sin(W0 * t)

    # outer voltage loop with anti-windup (conditional integration + clamp)
    e_v = VDC_REF - vdc
    ki_int = KI_V * int_ev
    im_unsat = KP_V * e_v + ki_int
    im = max(-IM_LIM, min(IM_LIM, im_unsat))
    # stop integrating when the Ki*integral itself is at its clamp and e_v pushes further
    if (ki_int >= IM_LIM and e_v > 0) or (ki_int <= -IM_LIM and e_v < 0):
        d_int = 0.0
    else:
        d_int = e_v

    # inner current loop (P + ideal resonant on e_i)
    i_ref = im * math.sin(W0 * t - phi)
    e_i = i_ref - i
    r = KR_I * xd
    u = KP_I * e_i + r

    # modulation with nominal-bus feedforward
    m = (vs - u) / 400.0
    m = max(-1.0, min(1.0, m))
    v_conv = m * vdc

    di = (vs - v_conv) / L
    vdc_safe = vdc if vdc > 50.0 else 50.0   # guard against Vdc near 0
    dvdc = ((v_conv * i) / vdc_safe - vdc / R) / C

    dx = xd
    dxd = e_i - (W0 ** 2) * x
    return (di, dvdc, d_int, dx, dxd)


def simulate(phi):
    """RK4 simulation. Returns full (decimated) Vdc trace and last-window arrays."""
    s = (0.0, VDC0, 0.0, 0.0, 0.0)
    int_clamp = IM_LIM / KI_V

    # storage
    dec = 10                                  # decimation for full Vdc trace
    t_full = np.empty(N_STEPS // dec + 1)
    vdc_full = np.empty(N_STEPS // dec + 1)
    t_full[0], vdc_full[0] = 0.0, VDC0
    kfull = 1

    i_win = np.empty(N_METRIC)
    vdc_win = np.empty(N_METRIC)
    t_win = np.empty(N_METRIC)
    kwin = 0
    n_win_start = N_STEPS - N_METRIC

    t = 0.0
    for n in range(N_STEPS):
        k1 = deriv(t, s, phi)
        s2 = tuple(s[j] + 0.5 * DT * k1[j] for j in range(5))
        k2 = deriv(t + 0.5 * DT, s2, phi)
        s3 = tuple(s[j] + 0.5 * DT * k2[j] for j in range(5))
        k3 = deriv(t + 0.5 * DT, s3, phi)
        s4 = tuple(s[j] + DT * k3[j] for j in range(5))
        k4 = deriv(t + DT, s4, phi)
        s = tuple(s[j] + (DT / 6.0) * (k1[j] + 2 * k2[j] + 2 * k3[j] + k4[j])
                  for j in range(5))
        # hard clamp of the outer-loop integrator (belt and braces anti-windup)
        if s[2] > int_clamp:
            s = (s[0], s[1], int_clamp, s[3], s[4])
        elif s[2] < -int_clamp:
            s = (s[0], s[1], -int_clamp, s[3], s[4])

        t = (n + 1) * DT

        if (n + 1) % dec == 0:
            t_full[kfull] = t
            vdc_full[kfull] = s[1]
            kfull += 1
        if n >= n_win_start:
            t_win[kwin] = t
            i_win[kwin] = s[0]
            vdc_win[kwin] = s[1]
            kwin += 1

        if not math.isfinite(s[1]) or abs(s[1]) > 5000 or abs(s[0]) > 1000:
            raise RuntimeError(f"simulation diverged at t={t:.4f}s "
                               f"(i={s[0]:.1f}, Vdc={s[1]:.1f})")

    return t_full[:kfull], vdc_full[:kfull], t_win, i_win, vdc_win


# ----------------------------- metrics ---------------------------------------
def metrics(t_win, i_win, vdc_win):
    vs_win = VS_PK * np.sin(W0 * t_win)

    vdc_mean = float(np.mean(vdc_win))
    vdc_ripple_pp = float(np.max(vdc_win) - np.min(vdc_win))

    is_rms = float(np.sqrt(np.mean(i_win ** 2)))
    p = float(np.mean(vs_win * i_win))
    vs_rms = float(np.sqrt(np.mean(vs_win ** 2)))
    s_va = vs_rms * is_rms
    pf = p / s_va if s_va > 0 else 0.0

    # fundamental displacement of i vs v_s (v_s ~ sin(w0 t) reference)
    # i1 = A*sin + B*cos ; for i = Im*sin(w0 t - phi): A=Im*cos(phi), B=-Im*sin(phi)
    A = 2.0 * float(np.mean(i_win * np.sin(W0 * t_win)))
    B = 2.0 * float(np.mean(i_win * np.cos(W0 * t_win)))
    disp_deg = math.degrees(-math.atan2(B, A))   # positive = current lagging

    # THD via FFT over exactly 10 cycles; harmonics = multiples of 50 Hz up to 2 kHz
    N = len(i_win)
    spec = np.fft.rfft(i_win) / (N / 2.0)
    df = 1.0 / (N * DT)                          # = 5 Hz
    k1 = int(round(F0 / df))                     # fundamental bin (=10)
    fund = abs(spec[k1])
    harm2 = 0.0
    kh = 2 * k1
    while kh * df <= 2000.0 and kh < len(spec):
        harm2 += abs(spec[kh]) ** 2
        kh += k1
    thd_pct = 100.0 * math.sqrt(harm2) / fund if fund > 0 else float("nan")

    return dict(Vdc_mean=vdc_mean, Vdc_ripple_pp=vdc_ripple_pp, Is_rms=is_rms,
                P_W=p, S_VA=s_va, PF=pf, disp_deg=disp_deg, thd_pct=thd_pct,
                fund_amp=fund)


def settling_time(t_full, vdc_full, tol=8.0):
    """First time after which |Vdc - 400| <= tol forever (2% band)."""
    err = np.abs(vdc_full - VDC_REF)
    outside = np.where(err > tol)[0]
    if len(outside) == 0:
        return 0.0
    last_out = outside[-1]
    if last_out == len(t_full) - 1:
        return float("nan")      # never settles
    return float(t_full[last_out + 1])


# ----------------------------- main ------------------------------------------
def main():
    print(f"gains: Kp_v={KP_V} Ki_v={KI_V} Im_lim={IM_LIM} "
          f"Kp_i={KP_I} Kr_i={KR_I}  dt={DT} t_end={T_END}")
    print(f"closed-form: P_dc = 400^2/60 = {VDC_REF**2/R:.1f} W")
    print()

    rows = []
    header = ["phi_deg", "Vdc_mean_V", "Vdc_ripple_pp_V", "Is_rms_A", "P_W",
              "S_VA", "PF", "disp_deg", "THD_pct",
              "Is_rms_expected_A", "PF_expected"]

    for phi_deg in [0.0, 30.0, 45.0, -30.0]:
        phi = math.radians(phi_deg)
        t_full, vdc_full, t_win, i_win, vdc_win = simulate(phi)
        m = metrics(t_win, i_win, vdc_win)

        p_exp = VDC_REF ** 2 / R
        is_exp = p_exp / (VS_RMS * math.cos(phi))
        pf_exp = math.cos(phi)

        row = [phi_deg, m["Vdc_mean"], m["Vdc_ripple_pp"], m["Is_rms"], m["P_W"],
               m["S_VA"], m["PF"], m["disp_deg"], m["thd_pct"], is_exp, pf_exp]
        rows.append(row)

        print(f"phi={phi_deg:+6.1f} deg | Vdc_mean={m['Vdc_mean']:8.3f} V "
              f"(ripple pp {m['Vdc_ripple_pp']:5.2f} V) | "
              f"Is_rms={m['Is_rms']:7.3f} A (exp {is_exp:7.3f}) | "
              f"P={m['P_W']:8.1f} W | PF={m['PF']:6.4f} (exp {pf_exp:6.4f}) | "
              f"disp={m['disp_deg']:+7.3f} deg | THD={m['thd_pct']:6.3f} %")

        # tolerance checks (few %)
        assert abs(m["P_W"] - p_exp) / p_exp < 0.03, "P out of tolerance"
        assert abs(m["Is_rms"] - is_exp) / is_exp < 0.03, "Is_rms out of tolerance"
        assert abs(m["PF"] - pf_exp) < 0.02, "PF out of tolerance"
        assert abs(m["disp_deg"] - phi_deg) < 1.5, "displacement out of tolerance"
        assert abs(m["Vdc_mean"] - VDC_REF) < 0.02 * VDC_REF, "Vdc out of tolerance"

        if phi_deg == 0.0:
            ts = settling_time(t_full, vdc_full)
            # sanity: no growing oscillation -> compare Vdc excursion in two
            # consecutive late windows
            mask1 = (t_full >= 0.8) & (t_full < 1.0)
            mask2 = (t_full >= 1.0) & (t_full <= 1.2)
            exc1 = np.max(np.abs(vdc_full[mask1] - VDC_REF))
            exc2 = np.max(np.abs(vdc_full[mask2] - VDC_REF))
            print(f"    sanity(phi=0): Vdc 2%-settling time = {ts*1000:.1f} ms "
                  f"(target < 600 ms), |Vdc-400|max [0.8,1.0]s={exc1:.2f} V, "
                  f"[1.0,1.2]s={exc2:.2f} V (no growth: {exc2 <= exc1 * 1.05})")
            assert ts < 0.6, "Vdc settles too slowly"
            assert exc2 <= exc1 * 1.05, "oscillation growing"

    csv_path = os.path.join(OUTDIR, "answer_key_metrics.csv")
    with open(csv_path, "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f)
        w.writerow(header)
        for row in rows:
            w.writerow([f"{v:.6g}" if isinstance(v, float) else v for v in row])
    print(f"\nCSV written: {csv_path}")
    print("ALL CHECKS PASSED")


if __name__ == "__main__":
    main()
