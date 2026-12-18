from __future__ import annotations

import math
import re
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
MAIN = (ROOT / "Core/Src/main.c").read_text(encoding="utf-8-sig")
MENU = (ROOT / "Core/Src/menu.c").read_text(encoding="utf-8-sig")
INV = (ROOT / "MDK-ARM/Algorithm/inv/inv.c").read_text(encoding="utf-8-sig")


def macro(name: str) -> float:
    match = re.search(rf"#define\s+{name}\s+([0-9.]+)[fFuU]*\b", MAIN)
    if not match:
        raise AssertionError(f"missing numeric macro: {name}")
    return float(match.group(1))


# Fault shutdown must precede the snapshot/UI work, and formatting stays out of the ISR path.
trip_start = MAIN.index("static void PowerStage_TripDetailed(", MAIN.index("static void PowerStage_TripDetailed(") + 1)
trip_end = MAIN.index("static void PowerStage_Trip(", trip_start)
trip_body = MAIN[trip_start:trip_end]
assert trip_body.index("PowerStage_DisableAll();") < trip_body.index("PowerFault_Capture(")
assert trip_body.index("PowerFault_Capture(") < trip_body.index("g_power_fault = 1U;")
assert "snprintf" not in trip_body
assert "QPR CORRECTION LIMIT" in MENU
assert "MOD VECTOR LIMIT" in MENU
assert "PowerFaultSnapshot" in MAIN
assert "g_fault_detail_page ^= 1U" in MAIN
assert "cmd_sat_reason" in INV

# The bus loop must use the rolling 10 ms window, not the old non-overlapping block output.
assert "Udc_ctrl = UdcMovingAverage_Update(Udc);" in MAIN
assert "BlockAvg_Run(&g_udc_avg" not in MAIN

# Conservative energy-balance check for 36 Vrms input and a 5 W -> 116 W bus load step.
dt = 1.0 / 20000.0
capacitance = macro("UDC_BUS_CAPACITANCE_F")
kp_base = macro("UDC_LOOP_KP")
ki_base = macro("UDC_LOOP_KI")
kp_max = macro("UDC_ADAPT_KP_MAX")
ki_max = macro("UDC_ADAPT_KI_MAX")
sag_start = macro("UDC_ADAPT_SAG_START_V")
sag_full = macro("UDC_ADAPT_SAG_FULL_V")
attack = macro("UDC_ADAPT_ATTACK_ALPHA")
release = macro("UDC_ADAPT_RELEASE_ALPHA")
current_limit = macro("IS_PEAK_LIMIT_A")
window = int(macro("UDC_MOVING_AVG_SAMPLES"))

v_bus = 60.0
watts_per_peak_amp = 36.0 / math.sqrt(2.0)
ki_active = ki_base
integral = (5.0 / watts_per_peak_amp) / ki_base
adapt = 0.0
samples = [60.0] * window
running_sum = 60.0 * window
index = 0
minimum = v_bus
maximum = v_bus
peak_current = 0.0
recovery_ms = None

for step in range(int(0.8 / dt)):
    time_s = step * dt
    load_w = 5.0 if time_s < 0.05 else 116.0

    running_sum += v_bus - samples[index]
    samples[index] = v_bus
    index = (index + 1) % window
    feedback = running_sum / window

    sag = 60.0 - feedback
    request = max(0.0, min(1.0, (sag - sag_start) / (sag_full - sag_start)))
    alpha = attack if request > adapt else release
    adapt += alpha * (request - adapt)
    if adapt < 0.0001:
        adapt = 0.0

    kp_active = kp_base + (kp_max - kp_base) * adapt
    ki_next = ki_base + (ki_max - ki_base) * adapt
    if abs(ki_next - ki_active) > 0.0001:
        integral *= ki_active / ki_next
        ki_active = ki_next

    error = 60.0 - feedback
    integral_before = integral
    integral += error * dt
    peak_amp = kp_active * error + ki_active * integral
    if peak_amp > current_limit:
        peak_amp = current_limit
        integral = integral_before
    elif peak_amp < 0.0:
        peak_amp = 0.0
        integral = integral_before

    input_w = peak_amp * watts_per_peak_amp
    v_bus += (input_w - load_w) / (capacitance * max(v_bus, 1.0)) * dt
    peak_current = max(peak_current, peak_amp)

    if time_s >= 0.05:
        minimum = min(minimum, v_bus)
        maximum = max(maximum, v_bus)
        if recovery_ms is None and time_s > 0.055 and abs(v_bus - 60.0) <= 0.6:
            recovery_ms = (time_s - 0.05) * 1000.0

assert minimum >= 55.0, minimum
assert maximum <= 65.0, maximum
assert recovery_ms is not None and recovery_ms <= 150.0, recovery_ms
assert peak_current <= current_limit + 1e-6, peak_current

print(
    "Fault/adaptive-Udc test passed: shutdown precedes snapshot, fault cause is explicit, "
    f"and simplified 116 W step gives Vmin={minimum:.2f} V, "
    f"recovery={recovery_ms:.1f} ms, Ipk={peak_current:.2f} A."
)
