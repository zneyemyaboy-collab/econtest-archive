from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
ADC_C = ROOT / "Core" / "Src" / "adc.c"
ADC_H = ROOT / "Core" / "Inc" / "adc.h"
MAIN_C = ROOT / "Core" / "Src" / "main.c"
HRTIM_C = ROOT / "Core" / "Src" / "hrtim_spwm.c"

EXPECTED = {
    "ADC1_BUFFER_SIZE": "1U",
    "ADC2_BUFFER_SIZE": "1U",
    "ADC3_BUFFER_SIZE": "1U",
    "ADC4_BUFFER_SIZE": "1U",
    "ADC5_BUFFER_SIZE": "1U",
    "ADC_TOTAL_SAMPLE_COUNT": "5U",
}


def require(condition: bool, message: str) -> None:
    if not condition:
        raise AssertionError(message)


def main() -> int:
    adc_c = ADC_C.read_text(encoding="utf-8")
    adc_h = ADC_H.read_text(encoding="utf-8")
    main_c = MAIN_C.read_text(encoding="utf-8")
    hrtim_c = HRTIM_C.read_text(encoding="utf-8")

    for name, value in EXPECTED.items():
        require(
            re.search(rf"#\s*define\s+{name}\s+{value}\b", adc_h) is not None,
            f"缺少 {name}={value}",
        )

    expected_channels = {
        ("MX_ADC1_Init", "1"): "ADC_CHANNEL_3",
        ("MX_ADC2_Init", "2"): "ADC_CHANNEL_17",
        ("MX_ADC3_Init", "3"): "ADC_CHANNEL_2",
        ("MX_ADC4_Init", "4"): "ADC_CHANNEL_1",
        ("MX_ADC5_Init", "5"): "ADC_CHANNEL_6",
    }
    for (function, adc), channel in expected_channels.items():
        require(
            f"{function}(void) {{ ADC_InitOne(&hadc{adc}, ADC{adc}, {channel}); }}" in adc_c,
            f"{function} 的通道不是 {channel}",
        )

    for adc in range(1, 6):
        require(
            f"HAL_ADC_Start_DMA(&hadc{adc}, ADC{adc}_Data, ADC{adc}_BUFFER_SIZE)" in main_c,
            f"main.c 未启动 ADC{adc} DMA",
        )

    for adc in range(1, 4):
        require(
            f"ADC{adc}_Data[ADC{adc}_INDEX]" in main_c,
            f"main.c 未读取 ADC{adc} 数据",
        )

    require("ADC_TestMapping()" in main_c, "启动前未执行 ADC 映射自检")
    require("ADC_ControlSync_Enable()" in main_c, "DMA 完成中断策略未使能")
    require("HRTIM_Counters_StartSync()" in main_c, "HRTIM 计数器未在 DMA 启动后启动")
    require("Board_CalibrateAdcOffsets()" in main_c, "上电后未执行 ADC 直流偏置校准")
    require(
        main_c.index("HRTIM_Counters_StartSync()") < main_c.index("Board_CalibrateAdcOffsets()"),
        "ADC 偏置校准必须在 HRTIM 触发启动后执行",
    )
    require("ADC_CalibrateChannelOffset" in adc_c, "缺少单路 ADC 直流偏置校准函数")
    require("adc_offset_fail_mask" in adc_c, "缺少 ADC 偏置校准失败诊断")
    require("adc_offset_adc1" in main_c and "adc_offset_adc2" in main_c, "采样换算未使用实测偏置")
    require("measurement_mask == 0x07U" in main_c, "前三路 DMA 完成后未发布测量值")
    require(
        "ADC_FIXED_VDDA_V" in main_c and "ADC_FIXED_LSB_V" in main_c,
        "采样换算未使用固定VDDA",
    )
    require("ADC_CHANNEL_VREFINT" not in adc_c, "ADC4仍保留VREFINT采样")
    require(
        "__HAL_DMA_DISABLE_IT(&hdma_adc4, DMA_IT_TC);" in adc_c
        and "__HAL_DMA_DISABLE_IT(&hdma_adc5, DMA_IT_TC);" in adc_c,
        "ADC4/ADC5仍保留无用的20kHz DMA完成中断",
    )
    require("GRID_VOLTAGE_SENSE_GAIN" in main_c, "网侧电压增益未整理为独立常数")
    require("GRID_CURRENT_SENSE_GAIN" in main_c, "网侧电流增益未整理为独立常数")
    require("UDC_VOLTAGE_SENSE_GAIN" in main_c, "母线电压增益未整理为独立常数")
    require("INV_UAB_SENSE_GAIN" in main_c, "Uab增益未整理为独立常数")
    require("INV_UBC_SENSE_GAIN" in main_c, "Ubc增益未整理为独立常数")
    require("ADC_EXTERNALTRIG_HRTIM_TRG1" in adc_c, "ADC 触发源不是 HRTIM_TRG1")
    require("HRTIM_ADCTRIGGEREVENT13_TIMERF_CMP3" in hrtim_c, "HRTIM 未配置Timer F CMP3采样点")

    print(
        "ADC mapping test passed: 5 single-rank external channels use HRTIM TRG1 + "
        "circular DMA and fixed-VDDA named gain conversion."
    )
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except AssertionError as exc:
        print(f"ADC mapping test failed: {exc}", file=sys.stderr)
        raise SystemExit(1)
