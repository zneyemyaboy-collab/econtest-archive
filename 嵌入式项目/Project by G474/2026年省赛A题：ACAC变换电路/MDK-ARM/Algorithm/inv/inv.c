#include "inv.h"
#include "cordic.h"

#define INV_2PI          6.2831853f
#define INV_VLL_TO_VPHPK 0.81649658f    /* √2/√3：线电压有效值 → 相电压峰值 */

static inline float32_t inv_clampf(float32_t x, float32_t lo, float32_t hi)
{
    if (x < lo) return lo;
    if (x > hi) return hi;
    return x;
}

void INV_Init(InvController *inv)
{
    inv->vll_target_rms = INV_VLL_DEFAULT_RMS;
    inv->closed_loop_en = (INV_CLOSED_LOOP != 0) ? 1U : 0U;   /* 上电默认，运行中KEY1可切 */
    inv->modulation_mode = INV_MODULATION_DEFAULT;
	inv->fout_hz = INV_FOUT_DEFAULT_HZ;
	inv->omega_out = 6.2831853f * inv->fout_hz;
    QPR_Init(&inv->qpr_alpha, INV_QPR_KP, INV_QPR_KR, inv->omega_out, INV_QPR_WC, INV_TS);
    QPR_Init(&inv->qpr_beta,  INV_QPR_KP, INV_QPR_KR, inv->omega_out, INV_QPR_WC, INV_TS);
    inv->fb_mag_lp.tao  = INV_CHK_LP_TAO;
    inv->ref_mag_lp.tao = INV_CHK_LP_TAO;
    inv->dot_a_lp.tao   = INV_CHK_LP_TAO;
    inv->dot_b_lp.tao   = INV_CHK_LP_TAO;
    INV_Reset(inv);
}

/* 停机/启动前复位：相位、斜坡、PR 状态与反馈自检全部清零 */
void INV_Reset(InvController *inv)
{
    inv->theta = 0.0f;
    inv->ramp = 0.0f;
    QPR_Reset(&inv->qpr_alpha);
    QPR_Reset(&inv->qpr_beta);
    inv->fb_mag_lp.out = 0.0f;
    inv->ref_mag_lp.out = 0.0f;
    inv->dot_a_lp.out = 0.0f;
    inv->dot_b_lp.out = 0.0f;
    inv->fb_ok = 0U;
    inv->fb_fault = 0U;
    inv->fb_fault_reason = 0U;
    inv->fb_arm_count = 0U;
    inv->valpha_ref = 0.0f;
    inv->vbeta_ref = 0.0f;
    inv->valpha_meas = 0.0f;
    inv->vbeta_meas = 0.0f;
    inv->valpha_corr = 0.0f;
    inv->vbeta_corr = 0.0f;
    inv->valpha_corr_raw = 0.0f;
    inv->vbeta_corr_raw = 0.0f;
    inv->cmd_mag_before_limit = 0.0f;
    inv->cmd_mag_limit = 0.0f;
    inv->qpr_corr_limit = 0.0f;
    inv->cmd_saturated = 0U;
    inv->cmd_sat_reason = INV_SAT_REASON_NONE;
    inv->dpwm_active = 0U;
    inv->pwm.ta = 0.5f;
    inv->pwm.tb = 0.5f;
    inv->pwm.tc = 0.5f;
}


/*
 * 运行时切换开环/闭环（Mode2 页运行中按 KEY1 调用，无需重新烧录）。
 * 切入闭环时清除 fb_fault/fb_ok，让反馈自检重新武装一遍再投入；
 * 切回开环时 PR 状态由 ISR 自动持续清零，输出平滑回到纯前馈。
 * 示例：INV_SetClosedLoop(&INV, (uint8_t)(INV.closed_loop_en == 0U));  // 取反切换
 */
void INV_SetClosedLoop(InvController *inv, uint8_t en)
{
    inv->closed_loop_en = (en != 0U) ? 1U : 0U;
    inv->fb_fault = 0U;
    inv->fb_fault_reason = 0U;
    inv->fb_ok = 0U;
    inv->fb_arm_count = 0U;
    inv->valpha_corr = 0.0f;
    inv->vbeta_corr = 0.0f;
    inv->valpha_corr_raw = 0.0f;
    inv->vbeta_corr_raw = 0.0f;
    inv->cmd_mag_before_limit = 0.0f;
    inv->cmd_mag_limit = 0.0f;
    inv->qpr_corr_limit = 0.0f;
    inv->cmd_saturated = 0U;
    inv->cmd_sat_reason = INV_SAT_REASON_NONE;
    QPR_Reset(&inv->qpr_alpha);
    QPR_Reset(&inv->qpr_beta);
}

/*
 * 调制模式只建议在逆变停机时切换。复位控制状态与50%预装载值，确保下次启动
 * 从确定状态进入；主循环若增加运行时切换按键，必须先停止F/D/C三相输出。
 */
void INV_SetModulation(InvController *inv, InvModulationMode mode)
{
    inv->modulation_mode = (mode == INV_MOD_DPWM_MIN) ? INV_MOD_DPWM_MIN : INV_MOD_SVPWM;
    INV_Reset(inv);
}

/*
 * 每个开关周期调用一次（20 kHz 控制中断内）。
 * udc：实测母线电压（已低通、已限幅的归一化分母）
 * uab/ubc：实测线电压；run=0 时输出保持 50% 并复位内部状态。
 */
void INV_ControlISR(InvController *inv, float32_t udc, float32_t uab, float32_t ubc, uint8_t run)
{
    float32_t s_th, c_th;

    if (run == 0U)
    {
        if (inv->ramp != 0.0f) {INV_Reset(inv);}
        svpwm_output_duty(0.5f, 0.5f, 0.5f, &inv->pwm, SVPWM_BRIDGE_INV3PH);
        return;
    }

    /* ---- 内部振荡器（离网逆变，无需锁相） ---- */
    inv->theta += inv->omega_out * INV_TS;
    if (inv->theta >= INV_2PI) {inv->theta -= INV_2PI;}
    cordic_sin_cos_fast(inv->theta, &s_th, &c_th);

    /*
     * 30Hz赛题工况：使用1s线性幅值缓升。2A阻性负载在启动前已接好时，
     * 电压由0线性升到32V，负载电流便近似由0线性升到2A。
     * 60Hz保持原0.08s一阶软启动，避免改变已经验收的60Hz动态。
     */
    if (inv->fout_hz < 45.0f)
    {
        inv->ramp += INV_TS / INV_RAMP_TIME_30HZ;
        if (inv->ramp > 1.0f) {inv->ramp = 1.0f;}
    }
    else
    {
        inv->ramp += (1.0f - inv->ramp) * (INV_TS / INV_RAMP_TC);
    }

    /* ---- αβ 基准（正序：va=V·sinθ, vb 滞后 120°）----
     * 基准峰值动态钳在当前母线的 SVPWM 线性区内（0.96/√3≈0.554·Udc），
     * 防止母线只有二极管预充 33.9V 或运行中跌落时深度过调制。 */
    float32_t vref_gain = (inv->fout_hz < 45.0f) ? INV_VREF_GAIN_30HZ : INV_VREF_GAIN_60HZ;
    float32_t vph_pk = inv->vll_target_rms * INV_VLL_TO_VPHPK * vref_gain * inv->ramp;
    float32_t vph_max = INV_CMD_PHASE_MAX_PU * udc;
    if (vph_pk > vph_max) {vph_pk = vph_max;}
    float32_t va_ref = vph_pk * s_th;
    /* 当前F/D/C桥臂按a-b-c正序输出，故β轴取-cos；供体E/A/B映射中的+cos不可照搬。 */
    float32_t vb_ref = -vph_pk * c_th;
    inv->valpha_ref = va_ref;
    inv->vbeta_ref = vb_ref;

    /* ---- 供体方案的两路线电压重构 ----
     * Vα=(2Uab+Ubc)/3，Vβ=Ubc/√3。 */
    float32_t va_m = (2.0f * uab + ubc) * (1.0f / 3.0f);
    float32_t vb_m = ubc * ONE_BY_SQRT3;
    inv->valpha_meas = va_m;
    inv->vbeta_meas = vb_m;

    /* ---- 基准前馈 + 准PR 修正（与仿真 inv_Sum/inv_Sum1 结构一致）---- */
    float32_t ua_cmd = va_ref;
    float32_t ub_cmd = vb_ref;

    /* ---- 反馈确认与自检（Simple_LP 库 2Hz 低通，常开运行）----
     * 软起动爬到 30% 后，反馈幅值落在基准 0.5~2 倍窗口且两轴相关
     * (va_m·va_ref)为正（极性/相序正确）才确认反馈可用(fb_ok)。
     * 确认后幅值塌陷(<15%)或相关变负 → 锁存 fb_fault；
     * 闭环模式下软起动完成(>90%)仍未确认 → 同样置 fb_fault 告警。
     * PR 修正只在"闭环模式(closed_loop_en) 且 fb_ok"时注入。 */
    LP_Run(&inv->fb_mag_lp, fabsf(va_m) + fabsf(vb_m));
    LP_Run(&inv->ref_mag_lp, fabsf(va_ref) + fabsf(vb_ref));
    LP_Run(&inv->dot_a_lp, va_m * va_ref);
    LP_Run(&inv->dot_b_lp, vb_m * vb_ref);

    float32_t ref_armed = 0.6f * inv->vll_target_rms;   /* 稳态 ref_mag≈1.04·Vll，低压目标也能武装 */
    float32_t corr_norm = inv->ref_mag_lp.out * inv->fb_mag_lp.out;
    if ((inv->fb_fault == 0U) && (inv->fb_ok == 0U) && (inv->ramp > 0.3f) &&
        (inv->ref_mag_lp.out > ref_armed) &&
        (inv->fb_mag_lp.out > 0.5f * inv->ref_mag_lp.out) &&
        (inv->fb_mag_lp.out < 2.0f * inv->ref_mag_lp.out) &&
        (inv->dot_a_lp.out > 0.1f * corr_norm) &&
        (inv->dot_b_lp.out > 0.1f * corr_norm))
    {
        inv->fb_ok = 1U;
        inv->fb_arm_count = 0U;
    }
    if ((inv->fb_fault == 0U) && (inv->ramp > 0.4f) && (inv->ref_mag_lp.out > ref_armed))
    {
        uint8_t mag_dead = ((inv->fb_ok == 1U) &&
                            (inv->fb_mag_lp.out < 0.15f * inv->ref_mag_lp.out)) ? 1U : 0U;
        uint8_t pol_bad  = ((inv->dot_a_lp.out < -0.1f * corr_norm) ||
                            (inv->dot_b_lp.out < -0.1f * corr_norm)) ? 1U : 0U;
        uint8_t no_arm = 0U;
        if ((inv->closed_loop_en != 0U) && (inv->fb_ok == 0U) && (inv->ramp > 0.9f))
        {
            if (inv->fb_arm_count < INV_FB_ARM_TIMEOUT) {inv->fb_arm_count++;}
            if (inv->fb_arm_count >= INV_FB_ARM_TIMEOUT) {no_arm = 1U;}
        }
        else
        {
            inv->fb_arm_count = 0U;
        }
        if ((mag_dead != 0U) || (pol_bad != 0U) || (no_arm != 0U))
        {
            uint8_t reason = 0U;
            if (mag_dead != 0U) {reason |= INV_FB_FAULT_MAG_LOSS;}
            if (pol_bad != 0U)  {reason |= INV_FB_FAULT_POLARITY;}
            if (no_arm != 0U)   {reason |= INV_FB_FAULT_NOT_ARMED;}
            inv->fb_fault_reason = reason;
            inv->fb_fault = 1U;
            inv->fb_ok = 0U;
        }
    }

    if ((inv->closed_loop_en != 0U) && (inv->fb_ok == 1U))
    {
        /* 供体控制律：输出 = 基准前馈 + 0.09569 × QPR(ref-fbk)。 */
        float32_t z1a_old = inv->qpr_alpha.z1;
        float32_t z2a_old = inv->qpr_alpha.z2;
        float32_t z1b_old = inv->qpr_beta.z1;
        float32_t z2b_old = inv->qpr_beta.z2;
        float32_t corr_lim = INV_QPR_CORR_LIMIT_PU * udc;
        float32_t ca_raw = QPR_Update(&inv->qpr_alpha, va_ref, va_m) * INV_QPR_GAIN;
        float32_t cb_raw = QPR_Update(&inv->qpr_beta,  vb_ref, vb_m) * INV_QPR_GAIN;
        float32_t ca = inv_clampf(ca_raw, -corr_lim, corr_lim);
        float32_t cb = inv_clampf(cb_raw, -corr_lim, corr_lim);
        uint8_t sat_reason = ((ca != ca_raw) || (cb != cb_raw)) ?
                             INV_SAT_REASON_QPR_LIMIT : INV_SAT_REASON_NONE;

        ua_cmd += ca;
        ub_cmd += cb;

        /* 总矢量限制在SVPWM线性区，避免最后只靠占空比硬削顶。 */
        float32_t cmd_mag_sq = ua_cmd * ua_cmd + ub_cmd * ub_cmd;
        float32_t cmd_max_sq = vph_max * vph_max;
        if (cmd_mag_sq > cmd_max_sq)
        {
            float32_t scale = vph_max / sqrtf(cmd_mag_sq);
            ua_cmd *= scale;
            ub_cmd *= scale;
            sat_reason |= INV_SAT_REASON_VECTOR_LIMIT;
        }

        /* 饱和时回滚本拍谐振状态，避免QPR在限幅后继续积累。 */
        if (sat_reason != INV_SAT_REASON_NONE)
        {
            inv->qpr_alpha.z1 = z1a_old;
            inv->qpr_alpha.z2 = z2a_old;
            inv->qpr_beta.z1 = z1b_old;
            inv->qpr_beta.z2 = z2b_old;
        }
        inv->valpha_corr = ca;
        inv->vbeta_corr = cb;
        inv->valpha_corr_raw = ca_raw;
        inv->vbeta_corr_raw = cb_raw;
        inv->qpr_corr_limit = corr_lim;
        inv->cmd_mag_limit = vph_max;
        inv->cmd_mag_before_limit = (sat_reason != INV_SAT_REASON_NONE) ?
                                    sqrtf(cmd_mag_sq) : 0.0f;
        inv->cmd_saturated = (sat_reason != INV_SAT_REASON_NONE) ? 1U : 0U;
        inv->cmd_sat_reason = sat_reason;
    }
    else
    {
        /* 未投入时持续清零 PR 状态，切入闭环瞬间从零状态平滑起步 */
        QPR_Reset(&inv->qpr_alpha);
        QPR_Reset(&inv->qpr_beta);
        inv->valpha_corr = 0.0f;
        inv->vbeta_corr = 0.0f;
        inv->valpha_corr_raw = 0.0f;
        inv->vbeta_corr_raw = 0.0f;
        inv->cmd_mag_before_limit = 0.0f;
        inv->cmd_mag_limit = vph_max;
        inv->qpr_corr_limit = INV_QPR_CORR_LIMIT_PU * udc;
        inv->cmd_saturated = 0U;
        inv->cmd_sat_reason = INV_SAT_REASON_NONE;
    }

    /*
     * 桥枚举适配为本工程F/D/C三相桥。
     * 低调制度阶段保持连续SVPWM，避免DPWM的2%最小脉宽在软启动初段制造
     * 非零线电压；超过0.12·Udc后进入DPWMMIN，低于0.08·Udc才退出。
     * 两种调制的αβ基波指令相同，切换只改变共模零序与开关序列。
     */
    if (inv->modulation_mode == INV_MOD_DPWM_MIN)
    {
        float32_t cmd_mag_sq = ua_cmd * ua_cmd + ub_cmd * ub_cmd;
        float32_t dpwm_on = INV_DPWM_ENABLE_PU * udc;
        float32_t dpwm_off = INV_DPWM_DISABLE_PU * udc;

        if ((inv->dpwm_active == 0U) && (cmd_mag_sq >= dpwm_on * dpwm_on))
        {
            inv->dpwm_active = 1U;
        }
        else if ((inv->dpwm_active != 0U) && (cmd_mag_sq <= dpwm_off * dpwm_off))
        {
            inv->dpwm_active = 0U;
        }
    }
    else
    {
        inv->dpwm_active = 0U;
    }

    if (inv->dpwm_active != 0U)
    {
        dpwmmin_output_alpha_beta(ua_cmd, ub_cmd, 0.0f, udc,
                                  &inv->pwm, SVPWM_BRIDGE_INV3PH);
    }
    else
    {
        svpwm_output_alpha_beta(ua_cmd, ub_cmd, 0.0f, udc,
                                &inv->pwm, SVPWM_BRIDGE_INV3PH);
    }
}
