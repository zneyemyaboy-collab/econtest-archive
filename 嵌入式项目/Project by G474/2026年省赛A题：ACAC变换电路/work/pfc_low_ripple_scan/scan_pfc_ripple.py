from __future__ import annotations

import json
import math
import shutil
import sys
from pathlib import Path
from xmlrpc.client import ServerProxy

import numpy as np


def integral_mean(t: np.ndarray, y: np.ndarray) -> float:
    return float(np.trapezoid(y, t) / (t[-1] - t[0]))


def rms(t: np.ndarray, y: np.ndarray) -> float:
    return math.sqrt(max(0.0, integral_mean(t, y * y)))


def harmonic_rms(t: np.ndarray, y: np.ndarray, order: int, f0: float) -> float:
    w = 2.0 * math.pi * f0 * order
    a = 2.0 * integral_mean(t, y * np.cos(w * t))
    b = 2.0 * integral_mean(t, y * np.sin(w * t))
    return math.hypot(a, b) / math.sqrt(2.0)


def calculate_metrics(time: list[float], values: list[list[float]]) -> dict[str, float]:
    t_all = np.asarray(time, dtype=float)
    data = [np.asarray(channel, dtype=float) for channel in values]
    mask = (t_all >= 0.9) & (t_all <= 1.0)
    t = t_all[mask]
    vdc, us, isrc, iref, iamp, mod = [channel[mask] for channel in data]
    vdc_avg = integral_mean(t, vdc)
    us_rms = rms(t, us)
    is_rms = rms(t, isrc)
    p_in = integral_mean(t, us * isrc)
    i1 = harmonic_rms(t, isrc, 1, 50.0)
    harmonic = [harmonic_rms(t, isrc, n, 50.0) for n in range(2, 41)]
    thd = math.sqrt(sum(value * value for value in harmonic)) / i1
    i3 = harmonic[1]
    i5 = harmonic[3]
    residual = math.sqrt(max(0.0, is_rms * is_rms - i1 * i1)) / i1
    return {
        "vdc_avg_v": vdc_avg,
        "vdc_min_v": float(vdc.min()),
        "vdc_max_v": float(vdc.max()),
        "vdc_pp_v": float(vdc.max() - vdc.min()),
        "us_rms_v": us_rms,
        "is_rms_a": is_rms,
        "p_in_w": p_in,
        "pf": p_in / (us_rms * is_rms),
        "i1_rms_a": i1,
        "i3_rms_a": i3,
        "i5_rms_a": i5,
        "thd_2_40_pct": 100.0 * thd,
        "fullband_residual_pct": 100.0 * residual,
        "iamp_max_a": float(np.max(np.abs(iamp))),
        "iamp_limit_pct": 100.0 * float(np.mean(np.abs(iamp) >= 5.999)),
        "mod_max": float(np.max(np.abs(mod))),
        "mod_limit_pct": 100.0 * float(np.mean(np.abs(mod) >= 0.949)),
    }


def main() -> int:
    if len(sys.argv) < 3:
        raise SystemExit("usage: scan_pfc_ripple.py MODEL WORKDIR [K ...]")
    model = Path(sys.argv[1]).resolve()
    work_dir = Path(sys.argv[2]).resolve()
    gains = [float(item) for item in sys.argv[3:]] or [0.0, 0.1, 0.2, 0.3, 0.4, 0.5]
    work_dir.mkdir(parents=True, exist_ok=True)
    rpc_model = work_dir / "scan_model.plecs"
    shutil.copy2(model, rpc_model)
    server = ServerProxy("http://127.0.0.1:1080/RPC2", allow_none=True)
    rows = []
    for gain in gains:
        model_name = rpc_model.stem
        try:
            server.plecs.close(model_name)
        except Exception:
            pass
        server.plecs.load(str(rpc_model))
        result = server.plecs.simulate(model_name, {"ModelVars": {"RippleK": gain}})
        try:
            server.plecs.close(model_name)
        except Exception:
            pass
        metrics = calculate_metrics(result["Time"], result["Values"])
        metrics["ripple_k"] = gain
        rows.append(metrics)
        print(json.dumps(metrics, ensure_ascii=False, sort_keys=True), flush=True)
    (work_dir / "scan_metrics.json").write_text(json.dumps(rows, ensure_ascii=False, indent=2), encoding="utf-8")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
