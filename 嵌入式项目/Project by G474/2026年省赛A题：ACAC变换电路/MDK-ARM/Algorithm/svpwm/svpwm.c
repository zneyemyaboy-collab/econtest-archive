#include "svpwm.h"
#include "cordic.h"
#include "main.h"

#define SVPWM_PWM_PERIOD_TICKS   34000.0f
#define SVPWM_UDC_MIN            1.0e-6f

typedef enum
{
    DPWM_PHASE_A = 0,
    DPWM_PHASE_B = 1,
    DPWM_PHASE_C = 2
} DPWM_Phase;

/* 占空比限幅改为 [SVPWM_DUTY_MIN, SVPWM_DUTY_MAX]（原[0,1]）：
 * 保证高低管每周期都有最小开通/关断时间，自举供电不掉电。 */
static inline float32_t clamp01f(float32_t value)
{
    if (value < SVPWM_DUTY_MIN) return SVPWM_DUTY_MIN;
    if (value > SVPWM_DUTY_MAX) return SVPWM_DUTY_MAX;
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
    float32_t z_high;
    float32_t z_low;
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

    va = v_alpha + v_zero;
    vb = -0.5f * v_alpha + SQRT3_2 * v_beta + v_zero;
    vc = -0.5f * v_alpha - SQRT3_2 * v_beta + v_zero;

    v_max = va;
    v_min = va;

    if (vb > v_max) v_max = vb;
    if (vb < v_min) v_min = vb;
    if (vc > v_max) v_max = vc;
    if (vc < v_min) v_min = vc;

    z_high = 0.5f * Udc - v_max;
    z_low  = -0.5f * Udc - v_min;

    /*
     * 最近边界钳位：
     * 不依赖电流，适合逆变侧只有电压采样的情况。
     */
    v_offset = (z_high <= -z_low) ? z_high : z_low;

    inv_udc = 1.0f / Udc;

    svpwm->ta = clamp01f(0.5f + (va + v_offset) * inv_udc);
    svpwm->tb = clamp01f(0.5f + (vb + v_offset) * inv_udc);
    svpwm->tc = clamp01f(0.5f + (vc + v_offset) * inv_udc);

    svpwm_write_compare(svpwm, bridge);
}

/*
 * 低侧钳位不连续PWM（DPWMMIN）。
 *
 * 与上面的“最近边界钳位”不同，本函数始终把三相电压最小相钳到下母线：
 *     v_offset = -Udc/2 - min(va, vb, vc)
 * 被选中的桥臂占空比精确写0，使该桥臂停止20kHz翻转；另外两相仍保留
 * SVPWM_DUTY_MIN/SVPWM_DUTY_MAX安全窗口。三相每120电角度轮换一次，
 * 因而理论上可减少约1/3的逆变桥开关边沿。
 *
 * 选择低侧钳位是为了兼容常见自举高侧驱动：高侧保持关断、低侧保持导通，
 * 不会出现高侧连续导通数毫秒导致自举电容失电的问题。
 */
void dpwmmin_output_alpha_beta(float32_t v_alpha, float32_t v_beta, float32_t v_zero,
                               float32_t Udc, SVPWM_T *svpwm, SVPWM_Bridge bridge)
{
    float32_t va;
    float32_t vb;
    float32_t vc;
    float32_t v_min;
    float32_t v_offset;
    float32_t inv_udc;
    DPWM_Phase phase_min;

    if (Udc <= SVPWM_UDC_MIN)
    {
        svpwm->ta = 0.0f;
        svpwm->tb = 0.0f;
        svpwm->tc = 0.0f;
        svpwm_write_compare(svpwm, bridge);
        return;
    }

    va = v_alpha + v_zero;
    vb = -0.5f * v_alpha + SQRT3_2 * v_beta + v_zero;
    vc = -0.5f * v_alpha - SQRT3_2 * v_beta + v_zero;

    v_min = va;
    phase_min = DPWM_PHASE_A;
    if (vb < v_min)
    {
        v_min = vb;
        phase_min = DPWM_PHASE_B;
    }
    if (vc < v_min)
    {
        v_min = vc;
        phase_min = DPWM_PHASE_C;
    }

    v_offset = -0.5f * Udc - v_min;
    inv_udc = 1.0f / Udc;

    svpwm->ta = clamp01f(0.5f + (va + v_offset) * inv_udc);
    svpwm->tb = clamp01f(0.5f + (vb + v_offset) * inv_udc);
    svpwm->tc = clamp01f(0.5f + (vc + v_offset) * inv_udc);

    /*
     * 只允许被选中的一相进入真正0占空比。扇区边界可能有两相电压相等，
     * 仍只钳位其中一相，另一相保持最小脉宽，便于保护逻辑检查“恰好一相钳位”。
     */
    if (phase_min == DPWM_PHASE_A) {svpwm->ta = 0.0f;}
    else if (phase_min == DPWM_PHASE_B) {svpwm->tb = 0.0f;}
    else {svpwm->tc = 0.0f;}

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

/******************** 最大电流钳位DPWMA*************************/
static inline float32_t absf32(float32_t x)
{
    return (x >= 0.0f) ? x : -x;
}

static inline float32_t get_phase_current_abs(DPWM_Phase phase,
                                               float32_t ia,
                                               float32_t ib,
                                               float32_t ic)
{
    switch (phase)
    {
        case DPWM_PHASE_A:
            return absf32(ia);

        case DPWM_PHASE_B:
            return absf32(ib);

        case DPWM_PHASE_C:
        default:
            return absf32(ic);
    }
}

void dpwma_max_current_output_alpha_beta(float32_t v_alpha,
                                         float32_t v_beta,
                                         float32_t v_zero,
                                         float32_t ia,
                                         float32_t ib,
                                         float32_t ic,
                                         float32_t Udc,
                                         SVPWM_T *svpwm,
                                         SVPWM_Bridge bridge)
{
    float32_t va;
    float32_t vb;
    float32_t vc;

    float32_t v_max;
    float32_t v_min;

    DPWM_Phase phase_max_v;
    DPWM_Phase phase_min_v;
    DPWM_Phase phase_max_i;

    float32_t abs_ia;
    float32_t abs_ib;
    float32_t abs_ic;

    float32_t z_high;
    float32_t z_low;
    float32_t v_offset;
    float32_t inv_udc;

    float32_t duty_a;
    float32_t duty_b;
    float32_t duty_c;

    if (Udc <= SVPWM_UDC_MIN)
    {
        svpwm->ta = 0.0f;
        svpwm->tb = 0.0f;
        svpwm->tc = 0.0f;
        svpwm_write_compare(svpwm, bridge);
        return;
    }

    va = v_alpha + v_zero;
    vb = -0.5f * v_alpha + SQRT3_2 * v_beta + v_zero;
    vc = -0.5f * v_alpha - SQRT3_2 * v_beta + v_zero;

    v_max = va;
    v_min = va;
    phase_max_v = DPWM_PHASE_A;
    phase_min_v = DPWM_PHASE_A;

    if (vb > v_max)
    {
        v_max = vb;
        phase_max_v = DPWM_PHASE_B;
    }

    if (vb < v_min)
    {
        v_min = vb;
        phase_min_v = DPWM_PHASE_B;
    }

    if (vc > v_max)
    {
        v_max = vc;
        phase_max_v = DPWM_PHASE_C;
    }

    if (vc < v_min)
    {
        v_min = vc;
        phase_min_v = DPWM_PHASE_C;
    }

    z_high = 0.5f * Udc - v_max;
    z_low  = -0.5f * Udc - v_min;

    abs_ia = absf32(ia);
    abs_ib = absf32(ib);
    abs_ic = absf32(ic);

    phase_max_i = DPWM_PHASE_A;

    if (abs_ib > abs_ia)
    {
        phase_max_i = DPWM_PHASE_B;
    }

    if ((abs_ic > abs_ia) && (abs_ic > abs_ib))
    {
        phase_max_i = DPWM_PHASE_C;
    }

    /*
     * 第一优先级：如果最大电流相刚好可以钳位，就钳它。
     */
    if (phase_max_i == phase_max_v)
    {
        /*
         * 最大电流相也是电压最大相，可以上钳位。
         */
        v_offset = z_high;
    }
    else if (phase_max_i == phase_min_v)
    {
        /*
         * 最大电流相也是电压最小相，可以下钳位。
         */
        v_offset = z_low;
    }
    else
    {
        /*
         * 最大电流相处于中间电压，不能直接钳位。
         * 退化为：在电压最大相和电压最小相中，
         * 选择电流绝对值更大的那一相钳位。
         */
        float32_t i_abs_max_v_phase;
        float32_t i_abs_min_v_phase;

        i_abs_max_v_phase = get_phase_current_abs(phase_max_v, ia, ib, ic);
        i_abs_min_v_phase = get_phase_current_abs(phase_min_v, ia, ib, ic);

        if (i_abs_max_v_phase >= i_abs_min_v_phase)
        {
            v_offset = z_high;
        }
        else
        {
            v_offset = z_low;
        }
    }

    inv_udc = 1.0f / Udc;

    duty_a = 0.5f + (va + v_offset) * inv_udc;
    duty_b = 0.5f + (vb + v_offset) * inv_udc;
    duty_c = 0.5f + (vc + v_offset) * inv_udc;

    svpwm->ta = clamp01f(duty_a);
    svpwm->tb = clamp01f(duty_b);
    svpwm->tc = clamp01f(duty_c);

    svpwm_write_compare(svpwm, bridge);
}

/******************************************************************
 * 三相占空比直接输出（限幅 + 写 HRTIM 比较寄存器）
 * 用途：控制环在外部算好三相占空比（例如叠加了逐相死区补偿）后，
 *       统一经本函数出口，避免各处直写寄存器。
 * 停机预装载 50% 也走它：svpwm_output_duty(0.5f,0.5f,0.5f,&pwm,SVPWM_BRIDGE_INV3PH);
 ******************************************************************/
void svpwm_output_duty(float32_t da, float32_t db, float32_t dc,
                       SVPWM_T *svpwm, SVPWM_Bridge bridge)
{
    svpwm->ta = clamp01f(da);
    svpwm->tb = clamp01f(db);
    svpwm->tc = clamp01f(dc);
    svpwm_write_compare(svpwm, bridge);
}
