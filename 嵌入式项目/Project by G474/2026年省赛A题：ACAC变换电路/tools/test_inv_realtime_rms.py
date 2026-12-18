from __future__ import annotations

import math
import re
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
MAIN = (ROOT / "Core/Src/main.c").read_text(encoding="utf-8-sig")
MENU = (ROOT / "Core/Src/menu.c").read_text(encoding="utf-8-sig")


def macro_int(name: str) -> int:
    match = re.search(rf"#define\s+{name}\s+([0-9]+)U\b", MAIN)
    if not match:
        raise AssertionError(f"missing integer macro: {name}")
    return int(match.group(1))


window_60 = macro_int("INV_RMS_WINDOW_60HZ")
window_30 = macro_int("INV_RMS_WINDOW_30HZ")
assert window_60 == 333
assert window_30 == 667
assert "MeterChannel_PushSample(&g_meter_uab" not in MAIN
assert "MeterChannel_PushSample(&g_meter_ubc" not in MAIN
assert "MeterChannel_PushSample(&g_meter_uca" not in MAIN
assert "InverterRms_Update(Uab_inv, Ubc_inv, Uca_inv, INV.fout_hz);" in MAIN

update_start = MAIN.index("static void InverterRms_Update(", MAIN.index("static void InverterRms_Update(") + 1)
update_end = MAIN.index("/***************************控制任务", update_start)
assert "sqrtf" not in MAIN[update_start:update_end]
assert "sqrtf(fmaxf(uab_ms, 0.0f))" in MENU


def rolling_rms(frequency_hz: float, window: int) -> float:
    sample_rate = 20000.0
    target_rms = 32.0
    peak = target_rms * math.sqrt(2.0)
    ring = [0.0] * window
    total = 0.0
    index = 0
    count = 0
    rms = 0.0

    for sample_index in range(window * 8):
        value = peak * math.sin(2.0 * math.pi * frequency_hz * sample_index / sample_rate)
        square = value * value
        if count < window:
            ring[index] = square
            total += square
            count += 1
        else:
            total += square - ring[index]
            ring[index] = square
        index = (index + 1) % window
        if count == window:
            rms = math.sqrt(max(total / window, 0.0))
    return rms


rms_60 = rolling_rms(60.0, window_60)
rms_30 = rolling_rms(30.0, window_30)
assert abs(rms_60 - 32.0) < 0.10, rms_60
assert abs(rms_30 - 32.0) < 0.10, rms_30

print(
    "Inverter realtime-RMS test passed: 333/667-point rolling windows, "
    f"60 Hz={rms_60:.3f} V, 30 Hz={rms_30:.3f} V, and no ISR sqrtf."
)
