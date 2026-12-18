#!/usr/bin/env python3
from __future__ import annotations

import argparse
import json
from pathlib import Path
import shutil
import xmlrpc.client

from plecs_acac_acceptance import analyze


def compact(name: str, metrics: dict) -> dict:
    return {
        "case": name,
        "input_voltage_rms_v": metrics["input"]["voltage_rms_v"],
        "input_power_factor": metrics["input"]["power_factor"],
        "input_current_peak_a": metrics["input"]["current_peak_a"],
        "dc_bus_mean_v": metrics["dc_bus"]["mean_v"],
        "line_rms_v": metrics["output"]["line_rms_v"],
        "line_thd_pct": metrics["output"]["line_thd_pct_h2_h40"],
        "phase_current_rms_a": metrics["output"]["phase_current_rms_a"],
        "output_frequency_hz": metrics["output"]["frequency_hz"],
        "output_power_w": metrics["output"]["power_w"],
        "efficiency_pct_idealized": metrics["efficiency_pct"],
        "pfc_mod_abs_max": max(
            abs(metrics["pfc_modulation"]["min"]),
            abs(metrics["pfc_modulation"]["max"]),
        ),
    }


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("model")
    parser.add_argument("--port", type=int, default=1080)
    parser.add_argument("--work-dir", default="work/plecs_acac_suite")
    parser.add_argument("--json-out", default="work/plecs_acac_suite/final_suite.json")
    parser.add_argument("--inductance-uh", type=float, default=500.0)
    args = parser.parse_args()

    source = Path(args.model).resolve()
    work_dir = Path(args.work_dir).resolve()
    work_dir.mkdir(parents=True, exist_ok=True)
    copied = work_dir / "final_suite.plecs"
    shutil.copy2(source, copied)

    inductance_h = args.inductance_uh * 1e-6
    pfc_gain_scale = args.inductance_uh / 500.0
    base = {
        "Vs_rms": 36.0,
        "f_in": 50.0,
        "f_out": 60.0,
        "Rph": 9.237604307,
        "L_boost": inductance_h,
        "L_inv": inductance_h,
        "Kp_i": 15.0 * pfc_gain_scale,
        "Kr_i": 400.0 * pfc_gain_scale,
        "Kp_v": 0.35,
        "Ki_v": 15.0,
        "Im_max": 7.0,
        "t_inv_start": 0.25,
        "T_inv_ramp": 0.08,
        "INV_QPR_KP": 0.2,
        "INV_QPR_KR": 200.0,
        "INV_QPR_WC": 2.0,
        "INV_QPR_GAIN": 0.01569,
        "INV_VREF_GAIN_30HZ": 1.00375,
        "INV_VREF_GAIN_60HZ": 1.0,
    }
    cases = [
        ("60Hz_2A", {}),
        ("30Hz_2A", {"f_out": 30.0}),
        ("30Hz_0p2A", {"f_out": 30.0, "Rph": 92.37604307}),
        ("30Hz_2A_Vin31", {"f_out": 30.0, "Vs_rms": 31.0}),
        ("30Hz_2A_Vin41", {"f_out": 30.0, "Vs_rms": 41.0}),
    ]

    server = xmlrpc.client.ServerProxy(f"http://127.0.0.1:{args.port}/RPC2", allow_none=True)
    model_name = copied.stem
    results = []
    try:
        try:
            server.plecs.close(model_name)
        except Exception:
            pass
        server.plecs.load(str(copied))
        for name, override in cases:
            model_vars = {**base, **override}
            raw = server.plecs.simulate(
                model_name,
                {"SolverOpts": {"TimeSpan": 0.8}, "ModelVars": model_vars},
            )
            item = compact(name, analyze(raw, model_vars, cycles=6))
            results.append(item)
            print(json.dumps(item, ensure_ascii=False), flush=True)
    finally:
        try:
            server.plecs.close(model_name)
        except Exception:
            pass

    encoded = json.dumps(results, ensure_ascii=False, indent=2)
    output = Path(args.json_out)
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(encoded + "\n", encoding="utf-8-sig")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
