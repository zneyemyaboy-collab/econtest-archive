#include "svpwm.h"
#include "cordic.h"
#include "main.h"

#define SVPWM_PWM_PERIOD_TICKS   34000.0f
#define SVPWM_UDC_MIN            1.0e-6f

static inline float32_t clamp01f(float32_t value)
{
    if (value < 0.0f) return 0.0f;
    if (value > 1.0f) return 1.0f;
    return value;
}

static void svpwm_write_compare(const SVPWM_T *svpwm, SVPWM_Bridge bridge)
{
    uint32_t ta_ticks = (uint32_t)(svpwm->ta * SVPWM_PWM_PERIOD_TICKS);
    uint32_t tb_ticks = (uint32_t)(svpwm->tb * SVPWM_PWM_PERIOD_TICKS);
    uint32_t tc_ticks = (uint32_t)(svpwm->tc * SVPWM_PWM_PERIOD_TICKS);

    if (bridge == SVPWM_BRIDGE_RECTIFIER)
    {
        HRTIM1->sTimerxRegs[HRTIM_TIMERINDEX_TIMER_F].CMP1xR = ta_ticks;
        HRTIM1->sTimerxRegs[HRTIM_TIMERINDEX_TIMER_D].CMP1xR = tb_ticks;
        HRTIM1->sTimerxRegs[HRTIM_TIMERINDEX_TIMER_C].CMP1xR = tc_ticks;
    }
    else
    {
        HRTIM1->sTimerxRegs[HRTIM_TIMERINDEX_TIMER_E].CMP1xR = ta_ticks;
        HRTIM1->sTimerxRegs[HRTIM_TIMERINDEX_TIMER_A].CMP1xR = tb_ticks;
        HRTIM1->sTimerxRegs[HRTIM_TIMERINDEX_TIMER_B].CMP1xR = tc_ticks;
    }
}

void clarke_transform(float32_t ua, float32_t ub, float32_t *v_alpha, float32_t *v_beta)
{
    *v_alpha = ua;
    *v_beta = (ua + 2.0f * ub) * ONE_BY_SQRT3;
}

void inverse_clarke_transform(float32_t v_alpha, float32_t v_beta,
                              float32_t *ua, float32_t *ub, float32_t *uc)
{
    *ua = v_alpha;
    *ub = -0.5f * v_alpha + SQRT3_2 * v_beta;
    *uc = -0.5f * v_alpha - SQRT3_2 * v_beta;
}

void park_transform(float32_t v_alpha, float32_t v_beta, float32_t theta,
                    float32_t *v_d, float32_t *v_q)
{
    float32_t sin_theta;
    float32_t cos_theta;

    cordic_sin_cos_fast(theta, &sin_theta, &cos_theta);
    *v_d = v_alpha * cos_theta + v_beta * sin_theta;
    *v_q = -v_alpha * sin_theta + v_beta * cos_theta;
}

void inverse_park_transform(float32_t v_d, float32_t v_q, float32_t theta,
                            float32_t *v_alpha, float32_t *v_beta)
{
    float32_t sin_theta;
    float32_t cos_theta;

    cordic_sin_cos_fast(theta, &sin_theta, &cos_theta);
    *v_alpha = v_d * cos_theta - v_q * sin_theta;
    *v_beta = v_d * sin_theta + v_q * cos_theta;
}

void svpwm_output_alpha_beta(float32_t v_alpha, float32_t v_beta, float32_t v_zero,
                             float32_t Udc, SVPWM_T *svpwm, SVPWM_Bridge bridge)
{
    float32_t va;
    float32_t vb;
    float32_t vc;
    float32_t v_max;
    float32_t v_min;
    float32_t v_offset;
    float32_t inv_udc;

    if (Udc <= SVPWM_UDC_MIN)
    {
        svpwm->ta = 0.0f;
        svpwm->tb = 0.0f;
        svpwm->tc = 0.0f;
        svpwm_write_compare(svpwm, bridge);
        return;
    }

    va = v_alpha;
    vb = -0.5f * v_alpha + SQRT3_2 * v_beta;
    vc = -0.5f * v_alpha - SQRT3_2 * v_beta;

    v_max = va;
    v_min = va;
    if (vb > v_max) v_max = vb;
    if (vb < v_min) v_min = vb;
    if (vc > v_max) v_max = vc;
    if (vc < v_min) v_min = vc;

    v_offset = -0.5f * (v_max + v_min);
    inv_udc = 1.0f / Udc;

    svpwm->ta = clamp01f(0.5f + (va + v_offset + v_zero) * inv_udc);
    svpwm->tb = clamp01f(0.5f + (vb + v_offset + v_zero) * inv_udc);
    svpwm->tc = clamp01f(0.5f + (vc + v_offset + v_zero) * inv_udc);

    svpwm_write_compare(svpwm, bridge);
}

void dpwma_output_alpha_beta(float32_t v_alpha, float32_t v_beta, float32_t v_zero,
                             float32_t Udc, SVPWM_T *svpwm, SVPWM_Bridge bridge)
{
    float32_t va;
    float32_t vb;
    float32_t vc;
    float32_t v_max;
    float32_t v_min;
    float32_t v_offset;
    float32_t z_high;
    float32_t z_low;
    float32_t inv_udc;

    if (Udc <= SVPWM_UDC_MIN)
    {
        svpwm->ta = 0.0f;
        svpwm->tb = 0.0f;
        svpwm->tc = 0.0f;
        svpwm_write_compare(svpwm, bridge);
        return;
    }

    va = v_alpha;
    vb = -0.5f * v_alpha + SQRT3_2 * v_beta;
    vc = -0.5f * v_alpha - SQRT3_2 * v_beta;

    v_max = va;
    v_min = va;
    if (vb > v_max) v_max = vb;
    if (vb < v_min) v_min = vb;
    if (vc > v_max) v_max = vc;
    if (vc < v_min) v_min = vc;

    z_high = 0.5f * Udc - v_max;
    z_low = -0.5f * Udc - v_min;
    v_offset = (z_high <= -z_low) ? z_high : z_low;
    inv_udc = 1.0f / Udc;

    svpwm->ta = clamp01f(0.5f + (va + v_offset + v_zero) * inv_udc);
    svpwm->tb = clamp01f(0.5f + (vb + v_offset + v_zero) * inv_udc);
    svpwm->tc = clamp01f(0.5f + (vc + v_offset + v_zero) * inv_udc);

    svpwm_write_compare(svpwm, bridge);
}

float32_t svpwm_calc_z0(float32_t v_alpha, float32_t v_beta)
{
    float32_t va = v_alpha;
    float32_t vb = -0.5f * v_alpha + SQRT3_2 * v_beta;
    float32_t vc = -0.5f * v_alpha - SQRT3_2 * v_beta;

    float32_t v_max = va;
    float32_t v_min = va;

    if (vb > v_max) v_max = vb;
    if (vb < v_min) v_min = vb;
    if (vc > v_max) v_max = vc;
    if (vc < v_min) v_min = vc;

    return -0.5f * (v_max + v_min);
}

float32_t dpwma_calc_z0(float32_t v_alpha, float32_t v_beta, float32_t Udc)
{
    float32_t va = v_alpha;
    float32_t vb = -0.5f * v_alpha + SQRT3_2 * v_beta;
    float32_t vc = -0.5f * v_alpha - SQRT3_2 * v_beta;

    float32_t v_max = va;
    float32_t v_min = va;
    float32_t z_high;
    float32_t z_low;

    if (Udc <= SVPWM_UDC_MIN)
    {
        return 0.0f;
    }

    if (vb > v_max) v_max = vb;
    if (vb < v_min) v_min = vb;
    if (vc > v_max) v_max = vc;
    if (vc < v_min) v_min = vc;

    z_high = 0.5f * Udc - v_max;
    z_low = -0.5f * Udc - v_min;

    return (z_high <= -z_low) ? z_high : z_low;
}
