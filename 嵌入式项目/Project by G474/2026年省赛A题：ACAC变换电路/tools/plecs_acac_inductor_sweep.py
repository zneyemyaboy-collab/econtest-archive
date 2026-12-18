#!/usr/bin/env python3
from __future__ import annotations

import argparse
import json
from pathlib import Path
import shutil
import xmlrpc.client

from plecs_acac_acceptance import analyze


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("model")
    parser.add_argument("--port", type=int, default=1080)
    parser.add_argument("--work-dir", default="work/plecs_acac_inductor_sweep")
    parser.add_argument("--inductors-uh", default="500,400,300,250,200,150,100")
    parser.add_argument("--time-span", type=float, default=0.4)
    parser.add_argument("--json-out", default="")
    args = parser.parse_args()

    source = Path(args.model).resolve()
    work_dir = Path(args.work_dir).resolve()
    work_dir.mkdir(parents=True, exist_ok=True)
    copied = work_dir / "inductor_sweep.plecs"
    shutil.copy2(source, copied)

    server = xmlrpc.client.ServerProxy(f"http://127.0.0.1:{args.port}/RPC2", allow_none=True)
    model_name = copied.stem
    try:
        try:
            server.plecs.close(model_name)
        except Exception:
            pass
        server.plecs.load(str(copied))
        results = []
        for inductance_uh in [float(x) for x in args.inductors_uh.split(",") if x.strip()]:
            inductance_h = inductance_uh * 1e-6
            scale = inductance_uh / 500.0
            model_vars = {
                "Vs_rms": 36.0,
                "f_in": 50.0,
                "f_out": 60.0,
                "Rph": 9.237604307,
                "L_boost": inductance_h,
                "L_inv": inductance_h,
                "Kp_i": 15.0 * scale,
                "Kr_i": 400.0 * scale,
                "Kp_v": 0.35,
                "Ki_v": 15.0,
                "Im_max": 7.0,
                "t_inv_start": 0.05,
                "T_inv_ramp": 0.03,
                "INV_QPR_KP": 0.2,
                "INV_QPR_KR": 200.0,
                "INV_QPR_WC": 2.0,
                "INV_QPR_GAIN": 0.01569,
                "INV_VREF_GAIN_30HZ": 1.00375,
                "INV_VREF_GAIN_60HZ": 1.0,
            }
            try:
                raw = server.plecs.simulate(
                    model_name,
                    {"SolverOpts": {"TimeSpan": args.time_span}, "ModelVars": model_vars},
                )
                metrics = analyze(raw, model_vars, cycles=6)
                line = metrics["output"]["line_rms_v"]
                item = {
                    "inductance_uh_each": inductance_uh,
                    "kp_i": model_vars["Kp_i"],
                    "kr_i": model_vars["Kr_i"],
                    "pf": metrics["input"]["power_factor"],
                    "input_current_thd_pct": metrics["input"]["current_thd_pct_h2_h40"],
                    "input_current_peak_a": metrics["input"]["current_peak_a"],
                    "line_rms_v": line,
                    "line_thd_max_pct": max(metrics["output"]["line_thd_pct_h2_h40"]),
                    "phase_current_rms_a": metrics["output"]["phase_current_rms_a"],
                    "inductor_current_peak_max_a": max(metrics["output"]["inductor_current_peak_a"]),
                    "pfc_mod_abs_max": max(abs(metrics["pfc_modulation"]["min"]), abs(metrics["pfc_modulation"]["max"])),
                    "passes_short_screen": (
                        metrics["input"]["power_factor"] >= 0.98
                        and max(metrics["output"]["line_thd_pct_h2_h40"]) <= 2.0
                        and metrics["input"]["current_peak_a"] <= 7.0
                        and max(abs(metrics["pfc_modulation"]["min"]), abs(metrics["pfc_modulation"]["max"])) < 0.999
                    ),
                }
            except Exception as exc:
                item = {
                    "inductance_uh_each": inductance_uh,
                    "kp_i": model_vars["Kp_i"],
                    "kr_i": model_vars["Kr_i"],
                    "error": f"{type(exc).__name__}: {exc}",
                    "passes_short_screen": False,
                }
            results.append(item)
            print(json.dumps(item, ensure_ascii=False), flush=True)

        encoded = json.dumps(results, ensure_ascii=False, indent=2)
        if args.json_out:
            Path(args.json_out).write_text(encoded + "\n", encoding="utf-8-sig")
    finally:
        try:
            server.plecs.close(model_name)
        except Exception:
            pass
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
