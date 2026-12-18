#ifndef __SVPWM_H
#define __SVPWM_H

#include "arm_math.h"

#ifndef PI               /* arm_math.h 也定义了 PI，加防护避免重定义告警 */
#define PI               3.14159265359f
#endif
#define PI_3             1.0471975511f
#define PI_2             1.5707963267f
#define SQRT2            1.4142135623f
#define SQRT3            1.7320508075f
#define SQRT3_2          0.8660254037844386f
#define SQRT2_SQRT3      0.8164965809f
#define ONE_BY_SQRT3     0.57735026919f

/* 占空比硬限幅：高低管每周期都保留最小导通时间（自举电容充电/采样窗口）。
 * 库内所有输出函数统一经过该限幅。 */
#define SVPWM_DUTY_MIN   0.02f
#define SVPWM_DUTY_MAX   0.98f

typedef struct
{
    float32_t ta;
    float32_t tb;
    float32_t tc;
} SVPWM_T;

typedef enum
{
    SVPWM_BRIDGE_INVERTER = 0,   /* HRTIM E/A/B —— 旧工程遗留！本工程 E/A 已被单相PFC整流全桥占用，严禁使用 */
    SVPWM_BRIDGE_RECTIFIER = 1   /* HRTIM F/D/C */
} SVPWM_Bridge;

/* 本工程三相逆变桥 = F/D/C（a相=TimerF/PC6,7  b相=TimerD/PB14,15  c相=TimerC/PB12,13）。
 * 枚举名是旧工程的历史命名，为不破坏兼容只加别名，勿改枚举值。
 *
 * 调用示例（20kHz 控制中断内，αβ电压指令 → 三相PWM）：
 *     SVPWM_T pwm;
 *     svpwm_output_alpha_beta(u_alpha, u_beta, 0.0f, Udc, &pwm, SVPWM_BRIDGE_INV3PH);
 * 若三相占空比已在外部算好（如叠加了逐相死区补偿），改用：
 *     svpwm_output_duty(da, db, dc, &pwm, SVPWM_BRIDGE_INV3PH);
 */
#define SVPWM_BRIDGE_INV3PH   SVPWM_BRIDGE_RECTIFIER

void clarke_transform(float32_t ua, float32_t ub, float32_t *v_alpha, float32_t *v_beta);
void inverse_clarke_transform(float32_t v_alpha, float32_t v_beta, float32_t *ua, float32_t *ub, float32_t *uc);
void park_transform(float32_t v_alpha, float32_t v_beta, float32_t theta, float32_t *v_d, float32_t *v_q);
void inverse_park_transform(float32_t v_d, float32_t v_q, float32_t theta, float32_t *v_alpha, float32_t *v_beta);

void svpwm_output_alpha_beta(float32_t v_alpha, float32_t v_beta, float32_t v_zero,
                             float32_t Udc, SVPWM_T *svpwm, SVPWM_Bridge bridge);
void svpwm_output_duty(float32_t da, float32_t db, float32_t dc,
                       SVPWM_T *svpwm, SVPWM_Bridge bridge);
void dpwma_output_alpha_beta(float32_t v_alpha, float32_t v_beta, float32_t v_zero,
                             float32_t Udc, SVPWM_T *svpwm, SVPWM_Bridge bridge);
void dpwmmin_output_alpha_beta(float32_t v_alpha, float32_t v_beta, float32_t v_zero,
                               float32_t Udc, SVPWM_T *svpwm, SVPWM_Bridge bridge);

float32_t svpwm_calc_z0(float32_t v_alpha, float32_t v_beta);
float32_t dpwma_calc_z0(float32_t v_alpha, float32_t v_beta, float32_t Udc);
void dpwma_max_current_output_alpha_beta(float32_t v_alpha,float32_t v_beta,
                                         float32_t v_zero,
                                         float32_t ia,
                                         float32_t ib,
                                         float32_t ic,
                                         float32_t Udc,
                                         SVPWM_T *svpwm,
                                         SVPWM_Bridge bridge);

#endif
