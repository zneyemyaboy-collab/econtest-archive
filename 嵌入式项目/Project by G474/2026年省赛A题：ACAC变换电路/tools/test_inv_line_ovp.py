from __future__ import annotations

import re
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
MAIN = (ROOT / "Core/Src/main.c").read_text(encoding="utf-8-sig")
MENU_H = (ROOT / "Core/Inc/menu.h").read_text(encoding="utf-8-sig")
MENU_C = (ROOT / "Core/Src/menu.c").read_text(encoding="utf-8-sig")


def macro_float(name: str) -> float:
    match = re.search(rf"#define\s+{name}\s+([0-9.]+)f\b", MAIN)
    if not match:
        raise AssertionError(f"missing float macro: {name}")
    return float(match.group(1))


def macro_int(name: str) -> int:
    match = re.search(rf"#define\s+{name}\s+([0-9]+)U\b", MAIN)
    if not match:
        raise AssertionError(f"missing integer macro: {name}")
    return int(match.group(1))


rms_open_pu = macro_float("INV_PROT_LINE_RMS_OV_OPEN_PU")
rms_closed_pu = macro_float("INV_PROT_LINE_RMS_OV_CLOSED_PU")
rms_confirm = macro_int("INV_PROT_LINE_RMS_CONFIRM_SAMPLES")

# 复现第三次截图：开环35.41 V不应被采样偏差误封波；闭环若达到同样数值，
# 则说明闭环已经明显偏离32 V目标，仍应按10%阈值保护。
snapshot_rms = 35.41
rms_open_limit = rms_open_pu * 32.0
rms_closed_limit = rms_closed_pu * 32.0
assert snapshot_rms < rms_open_limit
assert snapshot_rms > rms_closed_limit
assert abs(rms_open_limit - 38.4) < 1.0e-6
assert abs(rms_closed_limit - 35.2) < 1.0e-6
assert rms_confirm == 200

# DPWM同步原始值不能直接作为输出过压封波依据；连续追高包络只会重复误报。
assert "INV_PROT_LINE_RAW_UDC_PU" not in MAIN
assert "line_raw_limit" not in MAIN
assert "POWER_DETAIL_INV_OV_RAW_" not in MENU_H
assert "INV-RAW" not in MENU_C
assert "line_rms_max_sq > line_rms_limit_sq" in MAIN
assert "POWER_DETAIL_INV_OV_RMS_BC" in MENU_H
assert "RMS BC OVERVOLT" in MENU_C

# sqrtf只允许出现在确认故障的分支中，均方比较路径保持轻量。
rms_block = MAIN[MAIN.index("if (g_inv_rms_valid != 0U)") : MAIN.index("/*\n     * NaN", MAIN.index("if (g_inv_rms_valid != 0U)"))]
assert rms_block.index("line_rms_max_sq > line_rms_limit_sq") < rms_block.index("sqrtf")

print(
    "Inverter line-OVP test passed: "
    "raw DPWM sample trip removed, "
    f"open/closed RMS limits={rms_open_limit:.2f}/{rms_closed_limit:.2f} V, "
    f"rms_confirm={rms_confirm}."
)
