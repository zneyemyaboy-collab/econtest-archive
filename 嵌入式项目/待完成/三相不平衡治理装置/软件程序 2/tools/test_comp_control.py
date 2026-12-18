from pathlib import Path
import math
import re
import sys


ROOT = Path(__file__).resolve().parents[1]
MAIN_C = ROOT / "Core" / "Src" / "main.c"
HRTIM_C = ROOT / "Core" / "Src" / "hrtim_spwm.c"
HRTIM_H = ROOT / "Core" / "Inc" / "hrtim_spwm.h"
PR_H = ROOT / "MDK-ARM" / "Algorithm" / "pr" / "PR.h"


def read(path: Path) -> str:
    return path.read_text(encoding="utf-8", errors="strict")


def require(condition: bool, message: str) -> None:
    if not condition:
        raise AssertionError(message)


def compact(text: str) -> str:
    return re.sub(r"\s+", "", text)


def check_control_law(main: str, pr_h: str) -> None:
    source = compact(main)
    require("#defineCOMP_QPR_KP4.25f" in source, "QPR Kp drifted from active PLECS model")
    require("#defineCOMP_QPR_KR325.0f" in source, "QPR Kr drifted from active PLECS model")
    require("#defineCOMP_CURRENT_REF_LIMIT4.5f" in source, "compensation-current limit is not 4.5 A")
    require("#defineCOMP_MODULATION_LIMIT0.95f" in source, "modulation limit is not 0.95")
    require("Ica=ILa-Isa;" in source and "Icb=ILb-Isb;" in source and "Icc=ILc-Isc;" in source,
            "actual compensation current does not implement Is + Ic = IL")
    require("full_ica_ref=Comp_Clamp(ILa-Isa_ref,-COMP_CURRENT_REF_LIMIT,COMP_CURRENT_REF_LIMIT);" in source,
            "A-phase compensation reference law is missing")
    require("qpr_a=QPR_Update(ctrl_a,Ica_ref,Ica);" in source, "A-phase QPR feedback is missing")
    require("qpr_b=QPR_Update(ctrl_b,Icb_ref,Icb);" in source, "B-phase QPR feedback is missing")
    require("qpr_c=QPR_Update(ctrl_c,Icc_ref,Icc);" in source, "C-phase QPR feedback is missing")
    require("comp_vcmd_a=Uan+qpr_a;" in source, "grid-voltage feedforward is missing")
    require("half_bus=0.5f*Udc;" in source, "full DC bus is not normalized by Vdc/2")
    require("comp_duty_a=0.5f*(comp_mod_a+1.0f);" in source, "modulation-to-duty mapping is missing")
    require("voidQPR_Reset(QPRController*ctrl)" in compact(pr_h), "QPR reset helper is missing")

    # These are the user's latest ten-channel calibration chains. Keep them literal so a
    # later control edit cannot silently replace a measured scale with a generic gain.
    calibrated_terms = [
        "Uref*40.0f/7.8f*8.05f/23.81f*24.158f",
        "Uref*40.0f/13.84f*14.335f/24.15f*24.213f/23.86f*23.95f",
        "Uref*40.0f/12.92f*13.47f/24.05f*24.212f",
        "Uref*40.0f/9.3f*71.6f/92.0f*71.6f",
        "Iref/0.2f*1.0f/0.61f*0.652f/2.56f*2.49f/8.58f*1.06f/0.08f*1.03f",
        "Iref/0.5f*3.0f/1.21f*1.16f/2.4f*2.41f/0.87f*0.85f/0.75f*1.15f",
        "Iref/0.5f*1.37f/0.85f*1.055f/2.29f*2.31f/5.53f*1.07f/0.114f*1.05f",
        "Iref/0.2f*1.0f/0.61f*0.652f/2.56f*2.49f",
        "Iref/0.5f*3.0f/1.21f*1.16f/2.4f*2.41f",
        "Iref/0.5f*1.37f/0.85f*1.055f/2.29f*2.31f",
    ]
    for term in calibrated_terms:
        require(term in source, f"calibrated conversion chain drifted: {term}")


def check_gate_interlocks(main: str, hrtim_c: str, hrtim_h: str) -> None:
    source = compact(main)
    require("#defineCOMP_POWER_STAGE_COMMISSIONED0U" in source,
            "the current image is not compile-time locked to compute-only mode")
    require("#error\"Powerstageisnotcommissioned:" in source,
            "changing the commissioning macro would not fail closed")
    require("g_power_output_authorized=0U" in source, "power output is not default-locked")
    require("g_hardware_protection_ready=0U" in source, "hardware-protection interlock is not default-locked")
    require("g_split_bus_verified=0U" in source, "split-bus interlock is not default-locked")
    require("(COMP_POWER_STAGE_COMMISSIONED!=0U)&&" in source and
            "(g_power_output_authorized!=0U)&&" in source and
            "(g_hardware_protection_ready!=0U)&&" in source and
            "(g_split_bus_verified!=0U)" in source,
            "power gate does not require all three independent interlocks")
    require("HRTIM_All_Start();" not in main, "main.c still calls the six-bridge start helper")

    hrtim = compact(hrtim_c)
    require("HRTIM_OUTPUT_TA1|HRTIM_OUTPUT_TA2" in hrtim, "A bridge outputs missing")
    require("HRTIM_OUTPUT_TB1|HRTIM_OUTPUT_TB2" in hrtim, "B bridge outputs missing")
    require("HRTIM_OUTPUT_TE1|HRTIM_OUTPUT_TE2" in hrtim, "C bridge (Timer E) outputs missing")
    require("HAL_HRTIM_WaveformOutputStart(&hhrtim1,HRTIM_COMP_OUTPUT_MASK)" in hrtim,
            "compensation outputs are not enabled atomically with the selected mask")
    require("voidHRTIM_CompBridge_SetDuty(floatduty_a,floatduty_b,floatduty_c);" in compact(hrtim_h),
            "compensation bridge interface is missing from its active header")


def check_fixed_adc_timing(hrtim_c: str) -> None:
    source = compact(hrtim_c)
    require("#defineHRTIM_ADC_FIXED_TRIGGER_TICKS(HRTIM_COMP_PWM_PERIOD_TICKS/2U)" in source,
            "ADC trigger is not tied to one fixed point per PWM period")
    require("pCompareCfg.CompareValue=HRTIM_ADC_FIXED_TRIGGER_TICKS;" in source,
            "Timer A CMP3 is not initialized to the fixed control sample point")
    set_duty = source[source.index("voidHRTIM_CompBridge_SetDuty"):source.index("HAL_StatusTypeDefHRTIM_CompBridge_Start")]
    require("CMP3xR" not in set_duty, "duty update still moves the ADC trigger and jitters QPR Ts")
    require("HRTIM_CompSelectAdcTrigger" not in source, "obsolete dynamic ADC timing code remains")


def check_lcd_unbalance_indicator(main: str) -> None:
    source = compact(main)
    require("float32_tsource_current_unbalance_pct=0.0f;" in source,
            "source-current unbalance measurement is missing")
    require("uint8_tsource_current_unbalance_valid=0U;" in source,
            "unbalance validity state is missing")
    require("100.0f*source_rms_max_deviation/source_rms_mean" in source,
            "unbalance is not calculated from the three source-current RMS values")
    require("source_current_unbalance_valid=1U;" in source,
            "valid source-current unbalance result is never marked ready")
    require("I-UNB:%3.1f%%F:%02lX" in source,
            "LCD does not show the valid three-phase current unbalance percentage")
    require("I-UNB:CALCF:%02lX" in source,
            "LCD does not distinguish a pending RMS/unbalance calculation")


def check_qpr_stability() -> None:
    kp = 4.25
    kr = 325.0
    wc = 5.0
    w0 = 314.159265
    ts = 1.0 / 20000.0
    a = 2.0 / ts
    a0 = a * a + 2.0 * wc * a + w0 * w0
    a1 = (-2.0 * a * a + 2.0 * w0 * w0) / a0
    a2 = (a * a - 2.0 * wc * a + w0 * w0) / a0
    b0 = (2.0 * kr * wc * a) / a0
    require(kp > 0.0 and b0 > 0.0, "QPR gains are invalid")
    discriminant = a1 * a1 - 4.0 * a2
    require(discriminant < 0.0, "QPR poles are unexpectedly real")
    pole_radius = math.sqrt(a2)
    require(pole_radius < 1.0, f"QPR is unstable: pole radius {pole_radius}")
    require(abs(pole_radius - 0.999750046) < 1e-6, "QPR coefficient set drifted")


def main() -> int:
    main_c = read(MAIN_C)
    hrtim_c = read(HRTIM_C)
    hrtim_h = read(HRTIM_H)
    pr_h = read(PR_H)
    check_control_law(main_c, pr_h)
    check_gate_interlocks(main_c, hrtim_c, hrtim_h)
    check_fixed_adc_timing(hrtim_c)
    check_lcd_unbalance_indicator(main_c)
    check_qpr_stability()
    print("Compensation control test passed: law, QPR, PWM mapping, fixed sample period, and gate interlocks are consistent.")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except AssertionError as exc:
        print(f"Compensation control test failed: {exc}", file=sys.stderr)
        raise SystemExit(1)
