from __future__ import annotations

import json
import math
from pathlib import Path
import shutil
import tempfile
import xmlrpc.client

import numpy as np


SOURCE = Path(r"C:\Users\liaoliusheng\Desktop\2026年电赛A题\work\qpr_tuning\qpr_diagnostic.plecs")
ASCII_DIR = Path(tempfile.gettempdir()) / "qpr_rectifier_eval"
ASCII_MODEL = ASCII_DIR / "qpr_eval.plecs"
MODEL_NAME = ASCII_MODEL.stem
SERVER = xmlrpc.client.ServerProxy("http://127.0.0.1:1080/RPC2", allow_none=True)


def wrap_phase_deg(value: float) -> float:
    return (value + 180.0) % 360.0 - 180.0


def fundamental(signal: np.ndarray, time: np.ndarray) -> tuple[float, float, np.ndarray]:
    omega = 2.0 * math.pi * 50.0
    matrix = np.column_stack((np.sin(omega * time), np.cos(omega * time), np.ones_like(time)))
    coeff, *_ = np.linalg.lstsq(matrix, signal, rcond=None)
    amplitude = float(math.hypot(coeff[0], coeff[1]))
    phase_deg = float(math.degrees(math.atan2(coeff[1], coeff[0])))
    fitted = matrix @ coeff
    return amplitude, phase_deg, fitted


def evaluate(case: dict[str, float]) -> dict[str, float]:
    result = SERVER.plecs.simulate(MODEL_NAME, {"ModelVars": case})
    time = np.asarray(result["Time"], dtype=float)
    values = np.asarray(result["Values"], dtype=float)
    if values.ndim != 2 or values.shape[0] < 5:
        raise RuntimeError(f"Unexpected output shape: {values.shape}")

    uniform_time = np.arange(0.8, 1.0, 5.0e-6)
    current = np.interp(uniform_time, time, values[1])
    vdc = np.interp(uniform_time, time, values[2])
    reference = np.interp(uniform_time, time, values[3])
    modulation = np.interp(uniform_time, time, values[4])

    error = current - reference
    reference_rms = float(np.sqrt(np.mean(reference * reference)))
    error_rms = float(np.sqrt(np.mean(error * error)))
    current_amp, current_phase, current_fit = fundamental(current, uniform_time)
    reference_amp, reference_phase, _ = fundamental(reference, uniform_time)
    residual_rms = float(np.sqrt(np.mean((current - current_fit) ** 2)))

    harmonic_rms_sq = 0.0
    for harmonic in range(2, 41):
        omega = 2.0 * math.pi * 50.0 * harmonic
        sin_coeff = 2.0 * float(np.mean(current * np.sin(omega * uniform_time)))
        cos_coeff = 2.0 * float(np.mean(current * np.cos(omega * uniform_time)))
        harmonic_rms_sq += 0.5 * (sin_coeff * sin_coeff + cos_coeff * cos_coeff)

    fundamental_rms = current_amp / math.sqrt(2.0)
    return {
        **case,
        "nrmse_pct": 100.0 * error_rms / reference_rms,
        "peak_error_a": float(np.max(np.abs(error))),
        "current_amp_a": current_amp,
        "reference_amp_a": reference_amp,
        "amp_error_pct": 100.0 * (current_amp / reference_amp - 1.0),
        "phase_error_deg": wrap_phase_deg(current_phase - reference_phase),
        "residual_pct": 100.0 * residual_rms / fundamental_rms,
        "thd_2_40_pct": 100.0 * math.sqrt(harmonic_rms_sq) / fundamental_rms,
        "sat_pct": 100.0 * float(np.mean(np.abs(modulation) >= 0.999)),
        "vdc_mean_v": float(np.mean(vdc)),
        "vdc_min_v": float(np.min(vdc)),
        "vdc_max_v": float(np.max(vdc)),
    }


def main() -> None:
    ASCII_DIR.mkdir(parents=True, exist_ok=True)
    shutil.copy2(SOURCE, ASCII_MODEL)
    try:
        SERVER.plecs.close(MODEL_NAME)
    except Exception:
        pass
    SERVER.plecs.load(str(ASCII_MODEL))

    cases = [
        {"Kp_pr": kp, "Kr_pr": kr, "wc_pr": 5.0}
        for kp, kr in (
            (60.0, 600.0),
            (100.0, 150.0),
            (105.0, 150.0),
            (110.0, 150.0),
            (110.0, 160.0),
            (110.0, 170.0),
        )
    ]

    rows = []
    for case in cases:
        row = evaluate(case)
        rows.append(row)
        print(json.dumps(row, ensure_ascii=False), flush=True)

    rows.sort(key=lambda item: (item["nrmse_pct"], item["residual_pct"], item["sat_pct"]))
    print("BEST=" + json.dumps(rows[:8], ensure_ascii=False, indent=2))
    try:
        SERVER.plecs.close(MODEL_NAME)
    except Exception:
        pass


if __name__ == "__main__":
    main()
