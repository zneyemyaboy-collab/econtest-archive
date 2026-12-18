"""Compute steady-state metrics from the assembled PLECS model's Output vector."""

from __future__ import annotations

import json
import math
from pathlib import Path
import sys
import xmlrpc.client


DEFAULT_MODEL = Path(r"C:\Users\liaoliusheng\Desktop\电力电子主拓扑仿真\work\pfc_3ph_pr_softstart_rpc\rpc_model.plecs")
FREQ = 50.0
RPH = 18.0


def mean(values: list[float]) -> float:
    return sum(values) / len(values)


def rms(values: list[float]) -> float:
    return math.sqrt(mean([value * value for value in values]))


def peak_to_peak(values: list[float]) -> float:
    return max(values) - min(values)


def normal_channels(values: object) -> list[list[float]]:
    if not isinstance(values, list) or not values:
        raise RuntimeError("PLECS returned no Output channels")
    if all(isinstance(channel, list) for channel in values):
        return [[float(value) for value in channel] for channel in values]
    first = values[0]
    if isinstance(first, list) and all(isinstance(channel, list) for channel in first):
        return [[float(value) for value in channel] for channel in first]
    raise RuntimeError("Unrecognized PLECS Values shape")


def main() -> None:
    model = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else DEFAULT_MODEL
    model_name = model.stem
    if not model.exists():
        raise FileNotFoundError(model)
    server = xmlrpc.client.ServerProxy("http://127.0.0.1:1080/RPC2", allow_none=True)
    try:
        server.plecs.close(model_name)
    except Exception:
        pass
    server.plecs.load(str(model))
    try:
        result = server.plecs.simulate(model_name)
    finally:
        try:
            server.plecs.close(model_name)
        except Exception:
            pass

    time = [float(item) for item in result["Time"]]
    channels = normal_channels(result["Values"])
    if len(channels) != 14:
        raise RuntimeError(f"Expected 14 output channels, received {len(channels)}")
    start = time[-1] - 2.0 / FREQ
    indices = [index for index, value in enumerate(time) if value >= start]
    if not indices:
        raise RuntimeError("No samples in the final two cycles")

    selected = [[channel[index] for index in indices] for channel in channels]
    vgrid, igrid, vdc, _iref, _pfc_m, va, vb, vc, ia, ib, ic, da, db, dc = selected
    vll_ab = [a - b for a, b in zip(va, vb)]
    vll_bc = [b - c for b, c in zip(vb, vc)]
    vll_ca = [c - a for c, a in zip(vc, va)]
    i_sum = [a + b + c for a, b, c in zip(ia, ib, ic)]
    input_power = mean([v * i for v, i in zip(vgrid, igrid)])
    output_load_power = mean([(a * a + b * b + c * c) / RPH for a, b, c in zip(va, vb, vc)])
    input_pf = input_power / (rms(vgrid) * rms(igrid))

    vph = 220.0 / math.sqrt(3.0)
    w0 = 2.0 * math.pi * FREQ
    ref_a = [math.sqrt(2.0) * vph * math.sin(w0 * time[index]) for index in indices]
    ref_b = [math.sqrt(2.0) * vph * math.sin(w0 * time[index] + 2.0 * math.pi / 3.0) for index in indices]
    ref_c = [math.sqrt(2.0) * vph * math.sin(w0 * time[index] + 4.0 * math.pi / 3.0) for index in indices]

    metrics = {
        "window": {"start_s": start, "end_s": time[-1], "samples": len(indices)},
        "dc_bus": {"mean_V": mean(vdc), "pp_V": peak_to_peak(vdc)},
        "grid": {"vrms_V": rms(vgrid), "irms_A": rms(igrid), "mean_power_W": input_power, "pf_signed": input_pf},
        "inverter": {
            "phase_vrms_V": [rms(va), rms(vb), rms(vc)],
            "line_vrms_V": [rms(vll_ab), rms(vll_bc), rms(vll_ca)],
            "inductor_irms_A": [rms(ia), rms(ib), rms(ic)],
            "mean_resistive_load_power_W": output_load_power,
            "iabc_sum_max_abs_A": max(abs(value) for value in i_sum),
            "duty_min": min(min(da), min(db), min(dc)),
            "duty_max": max(max(da), max(db), max(dc)),
            "phase_tracking_rms_error_V": [
                rms([value - reference for value, reference in zip(va, ref_a)]),
                rms([value - reference for value, reference in zip(vb, ref_b)]),
                rms([value - reference for value, reference in zip(vc, ref_c)]),
            ],
        },
    }
    print(json.dumps(metrics, ensure_ascii=False, indent=2))


if __name__ == "__main__":
    main()
