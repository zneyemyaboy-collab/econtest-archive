#!/usr/bin/env python3
from __future__ import annotations

import argparse
import json
from pathlib import Path
import shutil
import xmlrpc.client

import numpy as np


LABELS = ["us", "is", "udc", "ua", "ub", "uc", "ia", "ib", "ic", "m_pfc"]


def parse_value(raw: str):
    value = raw.strip()
    lowered = value.lower()
    if lowered == "true":
        return True
    if lowered == "false":
        return False
    try:
        return int(value)
    except ValueError:
        pass
    try:
        return float(value)
    except ValueError:
        return value


def parse_assignments(items: list[str]) -> dict:
    values = {}
    for item in items:
        if "=" not in item:
            raise ValueError(f"Expected NAME=VALUE, got: {item}")
        name, raw = item.split("=", 1)
        values[name.strip()] = parse_value(raw)
    return values


def normalize_channels(values: object) -> list[np.ndarray]:
    if not isinstance(values, list) or not values:
        return []
    if all(isinstance(channel, list) for channel in values):
        return [np.asarray(channel, dtype=float) for channel in values]
    first = values[0]
    if isinstance(first, list) and all(isinstance(channel, list) for channel in first):
        return [np.asarray(channel, dtype=float) for channel in first]
    return []


def steady_uniform(time: np.ndarray, signal: np.ndarray, freq: float, cycles: int, fs: float = 100_000.0):
    end = float(time[-1])
    start = max(float(time[0]), end - cycles / freq)
    count = int(round((end - start) * fs))
    grid = start + np.arange(count, dtype=float) / fs
    return grid, np.interp(grid, time, signal)


def rms(signal: np.ndarray) -> float:
    return float(np.sqrt(np.mean(np.square(signal))))


def harmonic_metrics(signal: np.ndarray, fs: float, freq: float, max_harmonic: int = 40) -> dict:
    n = signal.size
    t = np.arange(n, dtype=float) / fs
    centered = signal - np.mean(signal)
    harmonic_rms = []
    for harmonic in range(1, max_harmonic + 1):
        coeff = 2.0 * np.mean(centered * np.exp(-1j * 2.0 * np.pi * harmonic * freq * t))
        harmonic_rms.append(float(abs(coeff) / np.sqrt(2.0)))
    fundamental = harmonic_rms[0]
    thd = float(np.sqrt(np.sum(np.square(harmonic_rms[1:]))) / max(fundamental, 1e-12) * 100.0)
    return {
        "fundamental_rms": fundamental,
        "thd_pct_h2_h40": thd,
        "dc": float(np.mean(signal)),
        "total_rms": rms(signal),
    }


def positive_crossing_frequency(time: np.ndarray, signal: np.ndarray) -> float:
    centered = signal - np.mean(signal)
    indices = np.flatnonzero((centered[:-1] < 0.0) & (centered[1:] >= 0.0))
    if indices.size < 2:
        return float("nan")
    crossings = []
    for idx in indices:
        y0, y1 = centered[idx], centered[idx + 1]
        frac = -y0 / (y1 - y0) if y1 != y0 else 0.0
        crossings.append(time[idx] + frac * (time[idx + 1] - time[idx]))
    return float(1.0 / np.mean(np.diff(crossings)))


def analyze(result: dict, model_vars: dict, cycles: int) -> dict:
    time = np.asarray(result.get("Time", []), dtype=float)
    channels = normalize_channels(result.get("Values", []))
    if time.size == 0 or len(channels) < len(LABELS):
        raise RuntimeError(f"Expected {len(LABELS)} output channels, got {len(channels)}")
    data = {label: channels[index] for index, label in enumerate(LABELS)}
    f_in = float(model_vars.get("f_in", model_vars.get("f0", 50.0)))
    f_out = float(model_vars.get("f_out", model_vars.get("f0", 50.0)))
    rph = float(model_vars.get("Rph", 14.0))

    tin, us = steady_uniform(time, data["us"], f_in, cycles)
    _, is_ = steady_uniform(time, data["is"], f_in, cycles)
    tout, ua = steady_uniform(time, data["ua"], f_out, cycles)
    _, ub = steady_uniform(time, data["ub"], f_out, cycles)
    _, uc = steady_uniform(time, data["uc"], f_out, cycles)
    _, ia = steady_uniform(time, data["ia"], f_out, cycles)
    _, ib = steady_uniform(time, data["ib"], f_out, cycles)
    _, ic = steady_uniform(time, data["ic"], f_out, cycles)
    _, udc = steady_uniform(time, data["udc"], f_out, cycles)
    _, m_pfc = steady_uniform(time, data["m_pfc"], f_in, cycles)

    uab, ubc, uca = ua - ub, ub - uc, uc - ua
    p_in = float(np.mean(us * is_))
    p_out = float(np.mean((np.square(ua) + np.square(ub) + np.square(uc)) / rph))
    s_in = rms(us) * rms(is_)
    pf = p_in / s_in if s_in > 1e-12 else float("nan")

    line_metrics = [harmonic_metrics(x, 100_000.0, f_out) for x in (uab, ubc, uca)]
    phase_current_rms = [rms(x) for x in (ua / rph, ub / rph, uc / rph)]
    result_metrics = {
        "model_vars": model_vars,
        "time_points": int(time.size),
        "input": {
            "voltage_rms_v": rms(us),
            "current_rms_a": rms(is_),
            "current_peak_a": float(np.max(np.abs(is_))),
            "power_w": p_in,
            "power_factor": pf,
            "current_thd_pct_h2_h40": harmonic_metrics(is_, 100_000.0, f_in)["thd_pct_h2_h40"],
            "frequency_hz": positive_crossing_frequency(tin, us),
        },
        "dc_bus": {
            "mean_v": float(np.mean(udc)),
            "min_v": float(np.min(udc)),
            "max_v": float(np.max(udc)),
            "ripple_pp_v": float(np.ptp(udc)),
        },
        "output": {
            "line_rms_v": [item["total_rms"] for item in line_metrics],
            "line_fundamental_rms_v": [item["fundamental_rms"] for item in line_metrics],
            "line_thd_pct_h2_h40": [item["thd_pct_h2_h40"] for item in line_metrics],
            "phase_current_rms_a": phase_current_rms,
            "inductor_current_peak_a": [float(np.max(np.abs(x))) for x in (ia, ib, ic)],
            "power_w": p_out,
            "frequency_hz": positive_crossing_frequency(tout, uab),
        },
        "efficiency_pct": p_out / p_in * 100.0 if p_in > 1e-12 else float("nan"),
        "pfc_modulation": {
            "min": float(np.min(m_pfc)),
            "max": float(np.max(m_pfc)),
            "saturation_fraction_abs_ge_0p999": float(np.mean(np.abs(m_pfc) >= 0.999)),
        },
    }
    return result_metrics


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("model")
    parser.add_argument("--port", type=int, default=1080)
    parser.add_argument("--work-dir", default="work/plecs_acac_acceptance")
    parser.add_argument("--model-var", action="append", default=[])
    parser.add_argument("--sim-option", action="append", default=[])
    parser.add_argument("--cycles", type=int, default=6)
    parser.add_argument("--json-out", default="")
    args = parser.parse_args()

    model_vars = parse_assignments(args.model_var)
    sim_options = parse_assignments(args.sim_option)
    source = Path(args.model).resolve()
    work_dir = Path(args.work_dir).resolve()
    work_dir.mkdir(parents=True, exist_ok=True)
    copied = work_dir / "acac_acceptance.plecs"
    shutil.copy2(source, copied)

    server = xmlrpc.client.ServerProxy(f"http://127.0.0.1:{args.port}/RPC2", allow_none=True)
    model_name = copied.stem
    try:
        try:
            server.plecs.close(model_name)
        except Exception:
            pass
        server.plecs.load(str(copied))
        options = {"SolverOpts": dict(sim_options)} if sim_options else {}
        if model_vars:
            options["ModelVars"] = model_vars
        raw = server.plecs.simulate(model_name, options) if options else server.plecs.simulate(model_name)
        metrics = analyze(raw, model_vars, args.cycles)
        encoded = json.dumps(metrics, ensure_ascii=False, indent=2)
        print(encoded)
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
