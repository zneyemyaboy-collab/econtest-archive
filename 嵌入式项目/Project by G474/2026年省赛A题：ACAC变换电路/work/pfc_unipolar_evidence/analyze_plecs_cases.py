#!/usr/bin/env python3
"""Run the diagnostic PLECS variants and compute steady-state waveform metrics."""

from __future__ import annotations

import csv
import gc
import json
from pathlib import Path
import shutil
import sys
import xmlrpc.client

import numpy as np


ROOT = Path(__file__).resolve().parent
RPC_HELPER_DIR = Path(
    r"C:\Users\liaoliusheng\.codex\skills\plecs-power-electronics-simulation\scripts"
)
sys.path.insert(0, str(RPC_HELPER_DIR))
import plecs_rpc_simulate as rpc  # noqa: E402


CASES = [
    ("bipolar_20k_step5us", ROOT / "pfc_bipolar_diag.plecs"),
    ("unipolar_20k_step5us", ROOT / "pfc_unipolar_diag.plecs"),
    ("unipolar_10k_step5us", ROOT / "pfc_unipolar_10k_diag.plecs"),
    ("bipolar_20k_step2p5us", ROOT / "pfc_bipolar_diag_halfstep.plecs"),
    ("unipolar_20k_step2p5us", ROOT / "pfc_unipolar_diag_halfstep.plecs"),
    ("unipolar_10k_step2p5us", ROOT / "pfc_unipolar_10k_diag_halfstep.plecs"),
]

PORT = 1080
WINDOW_START = 0.70
WINDOW_END = 0.80
UNIFORM_DT = 1e-6
FUNDAMENTAL_HZ = 50.0
MAX_HARMONIC = 40


def normalize_values(values: object) -> list[np.ndarray]:
    channels = rpc.normalize_values(values)
    return [np.asarray(channel, dtype=np.float64) for channel in channels]


def unique_last(times: np.ndarray, channels: list[np.ndarray]) -> tuple[np.ndarray, list[np.ndarray]]:
    if times.size < 2:
        return times, channels
    keep = np.r_[np.diff(times) > 0, True]
    return times[keep], [channel[keep] for channel in channels]


def interp_zoh(times: np.ndarray, values: np.ndarray, uniform_times: np.ndarray) -> np.ndarray:
    indices = np.searchsorted(times, uniform_times, side="right") - 1
    indices = np.clip(indices, 0, values.size - 1)
    return values[indices]


def harmonic_metrics(signal: np.ndarray, times: np.ndarray) -> dict[str, float | np.ndarray]:
    columns = [np.ones_like(times)]
    for harmonic in range(1, MAX_HARMONIC + 1):
        angle = 2.0 * np.pi * FUNDAMENTAL_HZ * harmonic * times
        columns.extend((np.sin(angle), np.cos(angle)))
    matrix = np.column_stack(columns)
    coeff, *_ = np.linalg.lstsq(matrix, signal, rcond=None)

    harmonic_rms = np.empty(MAX_HARMONIC, dtype=np.float64)
    for harmonic in range(1, MAX_HARMONIC + 1):
        sine_coeff = coeff[2 * harmonic - 1]
        cosine_coeff = coeff[2 * harmonic]
        harmonic_rms[harmonic - 1] = np.hypot(sine_coeff, cosine_coeff) / np.sqrt(2.0)

    reconstruction = matrix @ coeff
    residual = signal - reconstruction
    fundamental_rms = harmonic_rms[0]
    thd_2_to_40 = (
        np.sqrt(np.sum(harmonic_rms[1:] ** 2)) / fundamental_rms
        if fundamental_rms > 1e-12
        else np.nan
    )
    return {
        "dc": float(coeff[0]),
        "fundamental_rms": float(fundamental_rms),
        "thd_2_to_40": float(thd_2_to_40),
        "residual": residual,
        "residual_rms": float(np.sqrt(np.mean(residual**2))),
        "harmonic_rms": harmonic_rms,
    }


def dominant_frequency(signal: np.ndarray, dt: float, low_hz: float, high_hz: float) -> float:
    centered = signal - np.mean(signal)
    spectrum = np.abs(np.fft.rfft(centered * np.hanning(centered.size)))
    frequencies = np.fft.rfftfreq(centered.size, dt)
    selection = (frequencies >= low_hz) & (frequencies <= high_hz)
    if not np.any(selection):
        return float("nan")
    selected_indices = np.flatnonzero(selection)
    return float(frequencies[selected_indices[np.argmax(spectrum[selection])]])


def transition_count(gate: np.ndarray) -> int:
    binary = gate >= 0.5
    return int(np.count_nonzero(binary[1:] != binary[:-1]))


def analyze_result(result: dict) -> dict[str, float | int | dict[str, float]]:
    times = np.asarray(result.get("Time", []), dtype=np.float64)
    channels = normalize_values(result.get("Values", []))
    if len(channels) != 6:
        raise RuntimeError(f"Expected 6 output channels, received {len(channels)}")
    if times.size == 0:
        raise RuntimeError("PLECS returned no time vector")

    times, channels = unique_last(times, channels)
    us_raw, is_raw, vdc_raw, m_raw, pwm1_raw, pwm2_raw = channels
    start = max(WINDOW_START, float(times[0]))
    end = min(WINDOW_END, float(times[-1]))
    if end - start < 0.099:
        raise RuntimeError(f"Steady-state window is too short: {start} to {end}")

    uniform_times = np.arange(start, end, UNIFORM_DT, dtype=np.float64)
    us = np.interp(uniform_times, times, us_raw)
    current = np.interp(uniform_times, times, is_raw)
    vdc = np.interp(uniform_times, times, vdc_raw)
    modulation = np.interp(uniform_times, times, m_raw)
    pwm1 = interp_zoh(times, pwm1_raw, uniform_times)
    pwm2 = interp_zoh(times, pwm2_raw, uniform_times)

    voltage_harmonics = harmonic_metrics(us, uniform_times)
    current_harmonics = harmonic_metrics(current, uniform_times)
    current_residual = np.asarray(current_harmonics.pop("residual"))
    voltage_harmonics.pop("residual")
    current_harmonics.pop("harmonic_rms")
    voltage_harmonics.pop("harmonic_rms")

    bridge_state = (pwm1 >= 0.5).astype(np.int8) - (pwm2 >= 0.5).astype(np.int8)
    bridge_voltage = bridge_state.astype(np.float64) * vdc
    bridge_error = bridge_voltage - modulation * vdc

    input_v_rms = float(np.sqrt(np.mean(us**2)))
    input_i_rms = float(np.sqrt(np.mean(current**2)))
    input_power = float(np.mean(us * current))
    apparent_power = input_v_rms * input_i_rms
    power_factor = abs(input_power) / apparent_power if apparent_power > 1e-12 else np.nan
    duration = float(uniform_times[-1] - uniform_times[0] + UNIFORM_DT)
    pwm1_transitions = transition_count(pwm1)
    pwm2_transitions = transition_count(pwm2)
    bridge_transitions = int(np.count_nonzero(bridge_state[1:] != bridge_state[:-1]))

    return {
        "returned_time_points": int(times.size),
        "final_time_s": float(times[-1]),
        "window_start_s": float(start),
        "window_end_s": float(end),
        "input_voltage_rms_v": input_v_rms,
        "input_current_rms_a": input_i_rms,
        "input_current_fundamental_rms_a": float(current_harmonics["fundamental_rms"]),
        "input_current_thd_2_to_40_pct": 100.0 * float(current_harmonics["thd_2_to_40"]),
        "input_current_hf_residual_rms_a": float(current_harmonics["residual_rms"]),
        "input_current_hf_residual_pct_fund": (
            100.0
            * float(current_harmonics["residual_rms"])
            / float(current_harmonics["fundamental_rms"])
        ),
        "input_current_hf_residual_pkpk_a": float(np.ptp(current_residual)),
        "input_current_hf_dominant_hz": dominant_frequency(
            current_residual, UNIFORM_DT, 2_000.0, 100_000.0
        ),
        "input_real_power_w_signed": input_power,
        "input_power_factor_abs": float(power_factor),
        "vdc_mean_v": float(np.mean(vdc)),
        "vdc_ripple_pkpk_v": float(np.ptp(vdc)),
        "modulation_max_abs": float(np.max(np.abs(modulation))),
        "pwm1_transitions": pwm1_transitions,
        "pwm2_transitions": pwm2_transitions,
        "per_leg_switching_hz_from_edges_pwm1": pwm1_transitions / (2.0 * duration),
        "per_leg_switching_hz_from_edges_pwm2": pwm2_transitions / (2.0 * duration),
        "bridge_level_transitions": bridge_transitions,
        "bridge_level_transition_rate_hz": bridge_transitions / duration,
        "bridge_zero_state_pct": 100.0 * float(np.mean(bridge_state == 0)),
        "bridge_positive_state_pct": 100.0 * float(np.mean(bridge_state > 0)),
        "bridge_negative_state_pct": 100.0 * float(np.mean(bridge_state < 0)),
        "bridge_ripple_dominant_hz": dominant_frequency(
            bridge_error, UNIFORM_DT, 2_000.0, 100_000.0
        ),
    }


def run_case(server: xmlrpc.client.ServerProxy, name: str, source: Path) -> dict:
    if not source.exists():
        raise FileNotFoundError(source)
    rpc_dir = ROOT / "rpc_cases"
    rpc_dir.mkdir(parents=True, exist_ok=True)
    rpc_model = rpc_dir / f"{name}.plecs"
    shutil.copy2(source, rpc_model)
    model_name = rpc_model.stem
    try:
        server.plecs.close(model_name)
    except Exception:
        pass
    print(f"RUN {name}", flush=True)
    server.plecs.load(str(rpc_model))
    result = server.plecs.simulate(model_name)
    metrics = analyze_result(result)
    try:
        server.plecs.close(model_name)
    except Exception:
        pass
    print(
        f"DONE {name}: THD={metrics['input_current_thd_2_to_40_pct']:.5f}% "
        f"HF={metrics['input_current_hf_residual_rms_a']:.5f} A "
        f"bridge={metrics['bridge_ripple_dominant_hz']:.0f} Hz",
        flush=True,
    )
    del result
    gc.collect()
    return metrics


def main() -> int:
    started = False
    pids: list[int] = []
    all_results: dict[str, dict] = {}
    try:
        started, pids = rpc.start_server_if_needed(rpc.DEFAULT_PLECS_EXE, PORT, False)
        server = xmlrpc.client.ServerProxy(
            f"http://127.0.0.1:{PORT}/RPC2", allow_none=True
        )
        for name, source in CASES:
            all_results[name] = run_case(server, name, source)
    finally:
        rpc.stop_started_server(started, pids, False)

    json_path = ROOT / "plecs_comparison_metrics.json"
    json_path.write_text(
        json.dumps(all_results, ensure_ascii=False, indent=2), encoding="utf-8"
    )
    csv_path = ROOT / "plecs_comparison_metrics.csv"
    fieldnames = ["case"] + list(next(iter(all_results.values())).keys())
    with csv_path.open("w", newline="", encoding="utf-8-sig") as handle:
        writer = csv.DictWriter(handle, fieldnames=fieldnames)
        writer.writeheader()
        for name, metrics in all_results.items():
            writer.writerow({"case": name, **metrics})

    print(json.dumps(all_results, ensure_ascii=False, indent=2))
    print(f"WROTE {json_path}")
    print(f"WROTE {csv_path}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
