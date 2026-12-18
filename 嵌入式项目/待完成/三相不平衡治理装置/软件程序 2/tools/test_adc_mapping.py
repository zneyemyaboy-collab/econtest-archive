from pathlib import Path
import re
import sys


ROOT = Path(__file__).resolve().parents[1]
ADC_C = ROOT / "Core" / "Src" / "adc.c"
ADC_H = ROOT / "Core" / "Inc" / "adc.h"
MAIN_C = ROOT / "Core" / "Src" / "main.c"
HRTIM_C = ROOT / "Core" / "Src" / "hrtim_spwm.c"
HRTIM_H = ROOT / "Core" / "Inc" / "hrtim_spwm.h"


EXPECTED_BUFFER_DEFINES = {
    "ADC1_BUFFER_SIZE": "3U",
    "ADC2_BUFFER_SIZE": "2U",
    "ADC3_BUFFER_SIZE": "3U",
    "ADC4_BUFFER_SIZE": "1U",
    "ADC5_BUFFER_SIZE": "1U",
    "ADC_TOTAL_SAMPLE_COUNT": "10U",
}

EXPECTED_INDEX_DEFINES = {
    "ADC1_UA_INDEX": "0U",
    "ADC1_ILC_INDEX": "1U",
    "ADC1_ISA_INDEX": "2U",
    "ADC2_UB_INDEX": "0U",
    "ADC2_ISC_INDEX": "1U",
    "ADC3_UC_INDEX": "0U",
    "ADC3_ISB_INDEX": "1U",
    "ADC3_VBUS_INDEX": "2U",
    "ADC4_ILA_INDEX": "0U",
    "ADC5_ILB_INDEX": "0U",
}

EXPECTED_CHANNEL_SEQUENCE = {
    "hadc1": [
        ("ADC_CHANNEL_3", "ADC_REGULAR_RANK_1"),
        ("ADC_CHANNEL_4", "ADC_REGULAR_RANK_2"),
        ("ADC_CHANNEL_1", "ADC_REGULAR_RANK_3"),
    ],
    "hadc2": [
        ("ADC_CHANNEL_17", "ADC_REGULAR_RANK_1"),
        ("ADC_CHANNEL_12", "ADC_REGULAR_RANK_2"),
    ],
    "hadc3": [
        ("ADC_CHANNEL_2", "ADC_REGULAR_RANK_1"),
        ("ADC_CHANNEL_1", "ADC_REGULAR_RANK_2"),
        ("ADC_CHANNEL_3", "ADC_REGULAR_RANK_3"),
    ],
    "hadc4": [("ADC_CHANNEL_1", "ADC_REGULAR_RANK_1")],
    "hadc5": [("ADC_CHANNEL_6", "ADC_REGULAR_RANK_1")],
}

EXPECTED_GPIO_PINS = {
    "ADC1": ["GPIOA", "GPIO_PIN_0", "GPIO_PIN_2", "GPIO_PIN_3"],
    "ADC2": ["GPIOA", "GPIO_PIN_4", "GPIOB", "GPIO_PIN_2"],
    "ADC3": ["GPIOE", "GPIO_PIN_9", "GPIO_PIN_13", "GPIOB", "GPIO_PIN_1"],
    "ADC4": ["GPIOE", "GPIO_PIN_14"],
    "ADC5": ["GPIOE", "GPIO_PIN_8"],
}


def read(path: Path) -> str:
    return path.read_text(encoding="utf-8", errors="ignore")


def require(condition: bool, message: str) -> None:
    if not condition:
        raise AssertionError(message)


def normalized(text: str) -> str:
    return re.sub(r"\s+", "", text)


def check_define(source: str, name: str, value: str) -> None:
    pattern = rf"#\s*define\s+{re.escape(name)}\s+{re.escape(value)}\b"
    require(re.search(pattern, source) is not None, f"missing define {name} {value}")


def check_channel_sequence(adc_source: str) -> None:
    compact = normalized(adc_source)
    for handle, sequence in EXPECTED_CHANNEL_SEQUENCE.items():
        positions = []
        for channel, rank in sequence:
            needle = f"ADC_ConfigRegularChannel(&{handle},{channel},{rank},"
            pos = compact.find(needle)
            require(pos >= 0, f"missing {handle} {channel} {rank}")
            positions.append(pos)
        require(positions == sorted(positions), f"{handle} ranks are not configured in order")


def check_gpio_pins(adc_source: str) -> None:
    for adc, tokens in EXPECTED_GPIO_PINS.items():
        start = adc_source.find(f"adcHandle->Instance == {adc}")
        require(start >= 0, f"missing MSP block for {adc}")
        next_block = adc_source.find("adcHandle->Instance ==", start + 1)
        block = adc_source[start: next_block if next_block >= 0 else len(adc_source)]
        for token in tokens:
            require(token in block, f"{adc} MSP block missing {token}")


def check_main(main_source: str) -> None:
    for adc in range(1, 6):
        require(
            f"ADC{adc}_Data[ADC{adc}_BUFFER_SIZE]" in main_source,
            f"main.c missing ADC{adc}_Data per-ADC buffer size",
        )
        require(
            f"HAL_ADC_Start_DMA(&hadc{adc}, ADC{adc}_Data, ADC{adc}_BUFFER_SIZE)" in main_source,
            f"main.c missing ADC{adc} per-ADC DMA start length",
        )

    require("ADC_TestMapping()" in main_source, "main.c does not call ADC_TestMapping")
    require("ADC1_Data[ADC1_UA_INDEX]" in main_source, "main.c does not use ADC1_UA_INDEX")
    require("ADC2_Data[ADC2_UB_INDEX]" in main_source, "main.c does not use ADC2_UB_INDEX")
    require("ADC3_Data[ADC3_UC_INDEX]" in main_source, "main.c does not use ADC3_UC_INDEX")
    require("ADC3_Data[ADC3_VBUS_INDEX]" in main_source, "main.c does not use ADC3_VBUS_INDEX")
    require("ADC4_Data[ADC4_ILA_INDEX]" in main_source, "main.c does not use ADC4_ILA_INDEX")
    require("ADC5_Data[ADC5_ILB_INDEX]" in main_source, "main.c does not use ADC5_ILB_INDEX")
    require("ADC1_Data[ADC1_ILC_INDEX]" in main_source, "main.c does not use ADC1_ILC_INDEX")
    require("ADC1_Data[ADC1_ISA_INDEX]" in main_source, "main.c does not use ADC1_ISA_INDEX")
    require("ADC3_Data[ADC3_ISB_INDEX]" in main_source, "main.c does not use ADC3_ISB_INDEX")
    require("ADC2_Data[ADC2_ISC_INDEX]" in main_source, "main.c does not use ADC2_ISC_INDEX")
    require("HRTIM_Counters_StartSync()" in main_source, "main.c does not start HRTIM counters after ADC DMA setup")


def check_hrtim_sync_trigger(adc_source: str, hrtim_source: str, hrtim_header: str) -> None:
    require("ADC_EXTERNALTRIG_T6_TRGO" not in adc_source, "adc.c still uses TIM6 TRGO as an ADC trigger")

    for adc in range(1, 6):
        require(
            f"hadc{adc}.Init.ExternalTrigConv = ADC_EXTERNALTRIG_HRTIM_TRG1;" in adc_source,
            f"ADC{adc} is not triggered by HRTIM TRG1",
        )

    require(
        "ADC_EXTERNALTRIG_HRTIM_TRG1" in adc_source and "ADC_EXTERNALTRIG_HRTIM_TRG1" in adc_source[adc_source.find("uint8_t ADC_TestMapping(void)") :],
        "ADC_TestMapping does not validate HRTIM TRG1",
    )

    require(
        "HRTIM_ADCTriggerCfgTypeDef pADCTriggerCfg" in hrtim_source,
        "HRTIM ADC trigger config structure is missing",
    )
    require(
        "pADCTriggerCfg.UpdateSource = HRTIM_ADCTRIGGERUPDATE_TIMER_A;" in hrtim_source,
        "HRTIM ADC trigger update source is not Timer A",
    )
    require(
        "pADCTriggerCfg.Trigger = HRTIM_ADCTRIGGEREVENT13_TIMERA_CMP3;" in hrtim_source,
        "HRTIM ADC trigger source is not Timer A CMP3",
    )
    require(
        "HAL_HRTIM_ADCTriggerConfig(&hhrtim1, HRTIM_ADCTRIGGER_1, &pADCTriggerCfg)" in hrtim_source,
        "HRTIM ADC trigger 1 is not configured",
    )
    require(
        "HAL_HRTIM_ADCPostScalerConfig(&hhrtim1, HRTIM_ADCTRIGGER_1, 0U)" in hrtim_source,
        "HRTIM ADC trigger 1 postscaler is not set to every event",
    )
    require(
        "HAL_HRTIM_WaveformCompareConfig(&hhrtim1, HRTIM_TIMERINDEX_TIMER_A, HRTIM_COMPAREUNIT_3, &pCompareCfg)" in hrtim_source,
        "Timer A CMP3 is not configured for the ADC sampling point",
    )
    require(
        "void HRTIM_Counters_StartSync(void)" in hrtim_source and "void HRTIM_Counters_StartSync(void);" in hrtim_header,
        "synchronous HRTIM counter start helper is missing",
    )


def main() -> int:
    adc_c = read(ADC_C)
    adc_h = read(ADC_H)
    main_c = read(MAIN_C)
    hrtim_c = read(HRTIM_C)
    hrtim_h = read(HRTIM_H)

    for name, value in EXPECTED_BUFFER_DEFINES.items():
        check_define(adc_h, name, value)
    for name, value in EXPECTED_INDEX_DEFINES.items():
        check_define(adc_h, name, value)

    require("uint8_t ADC_TestMapping(void);" in adc_h, "adc.h missing ADC_TestMapping prototype")
    require("uint8_t ADC_TestMapping(void)" in adc_c, "adc.c missing ADC_TestMapping implementation")
    require("hadc1.Init.NbrOfConversion = ADC1_BUFFER_SIZE;" in adc_c, "ADC1 conversion count not tied to ADC1_BUFFER_SIZE")
    require("hadc2.Init.NbrOfConversion = ADC2_BUFFER_SIZE;" in adc_c, "ADC2 conversion count not tied to ADC2_BUFFER_SIZE")
    require("hadc3.Init.NbrOfConversion = ADC3_BUFFER_SIZE;" in adc_c, "ADC3 conversion count not tied to ADC3_BUFFER_SIZE")

    check_channel_sequence(adc_c)
    check_gpio_pins(adc_c)
    check_main(main_c)
    check_hrtim_sync_trigger(adc_c, hrtim_c, hrtim_h)

    print("ADC mapping test passed: 10 channels use HRTIM TRG1 sync trigger with tiered main usage.")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except AssertionError as exc:
        print(f"ADC mapping test failed: {exc}", file=sys.stderr)
        raise SystemExit(1)
