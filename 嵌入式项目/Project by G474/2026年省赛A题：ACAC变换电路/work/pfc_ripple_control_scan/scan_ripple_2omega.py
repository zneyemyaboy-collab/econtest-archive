#!/usr/bin/env python3
"""Native PLECS sweep for the control-only 2ω current-envelope prototype."""

from __future__ import annotations

import argparse
import csv
import json
import shutil
import sys
import xmlrpc.client
from pathlib import Path

import numpy as np


DEFAULT_MODEL = Path(__file__).with_name("pfc_ripple_2omega_prototype.plecs")
WINDOW_START = 0.9
WINDOW_STOP = 1.0
RESAMPLE_STEP = 5e-6


def parse_cases(raw: str) -> list[tuple[float, float]]:
    cases: list[tuple[float, float]] = []
    for item in raw.split(","):
        k2, imax = item.strip().split(":", 1)
        cases.append((float(k2), float(imax)))
    return cases


def harmonic_rms(wave: np.ndarray, t: np.ndarray, harmonic: int, f0: float) -> float:
    phase = 2.0 * np.pi * harmonic * f0 * t
    a = 2.0 * float(np.mean(wave * np.cos(phase)))
    b = 2.0 * float(np.mean(wave * np.sin(phase)))
    return float(np.hypot(a, b) / np.sqrt(2.0))


def metrics(result: dict, k2: float, imax: float) -> dict[str, float]:
    time = np.asarray(result["Time"], dtype=float)
    channels = [np.asarray(channel, dtype=float) for channel in result["Values"]]
    if len(channels) != 6:
        raise RuntimeError(f"Expected 6 diagnostic channels, received {len(channels)}")

    uniform_time = np.arange(WINDOW_START, WINDOW_STOP, RESAMPLE_STEP)
    samples = [np.interp(uniform_time, time, channel) for channel in channels]
    vdc, us, isrc, iref, iamp, mod = samples
    vrms = float(np.sqrt(np.mean(us * us)))
    irms = float(np.sqrt(np.mean(isrc * isrc)))
    pin = float(np.mean(us * isrc))
    i1 = harmonic_rms(isrc, uniform_time, 1, 50.0)
    harmonics = [harmonic_rms(isrc, uniform_time, order, 50.0) for order in range(2, 41)]
    thd = float(np.sqrt(np.sum(np.square(harmonics))) / i1 * 100.0)
    i3 = harmonics[1]
    i5 = harmonics[3]

    return {
        "K2_ripple": k2,
        "Im_max_setting_A": imax,
        "Vdc_mean_V": float(np.mean(vdc)),
        "Vdc_min_V": float(np.min(vdc)),
        "Vdc_max_V": float(np.max(vdc)),
        "Vdc_vpp_V": float(np.ptp(vdc)),
        "Us_rms_V": vrms,
        "Is_rms_A": irms,
        "Is_peak_A": float(np.max(np.abs(isrc))),
        "P_in_W": pin,
        "PF": float(pin / (vrms * irms)),
        "I1_rms_A": i1,
        "I3_rms_A": i3,
        "I3_to_I1_pct": float(i3 / i1 * 100.0),
        "I5_rms_A": i5,
        "THD_2_to_40_pct": thd,
        "Iamp_peak_A": float(np.max(np.abs(iamp))),
        "Iamp_at_limit_pct": float(np.mean(np.abs(iamp) >= imax - 1e-5) * 100.0),
        "Mod_peak_abs": float(np.max(np.abs(mod))),
        "Mod_at_0p95_pct": float(np.mean(np.abs(mod) >= 0.95 - 1e-6) * 100.0),
    }


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--model", type=Path, default=DEFAULT_MODEL)
    parser.add_argument("--out", type=Path, default=Path(__file__).with_name("scan_results.json"))
    parser.add_argument("--cases", required=True, help="Comma-separated K2:Im_max pairs")
    args = parser.parse_args()

    model = args.model.resolve()
    run_dir = model.parent / "rpc_scan_runtime"
    run_dir.mkdir(exist_ok=True)
    rpc_model = run_dir / "ripple_scan_model.plecs"
    shutil.copy2(model, rpc_model)
    server = xmlrpc.client.ServerProxy("http://127.0.0.1:1080/RPC2", allow_none=True)
    model_name = rpc_model.stem
    rows: list[dict[str, float]] = []

    for k2, imax in parse_cases(args.cases):
        try:
            server.plecs.close(model_name)
        except Exception:
            pass
        server.plecs.load(str(rpc_model))
        result = server.plecs.simulate(model_name, {"ModelVars": {"K2_ripple": k2, "Im_max": imax}})
        rows.append(metrics(result, k2, imax))
        server.plecs.close(model_name)
        print(json.dumps(rows[-1], ensure_ascii=False), flush=True)

    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(rows, ensure_ascii=False, indent=2), encoding="utf-8")
    with args.out.with_suffix(".csv").open("w", newline="", encoding="utf-8") as handle:
        writer = csv.DictWriter(handle, fieldnames=list(rows[0]))
        writer.writeheader()
        writer.writerows(rows)
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except Exception as exc:
        print(json.dumps({"error": str(exc), "type": type(exc).__name__}, ensure_ascii=False), file=sys.stderr)
        raise
