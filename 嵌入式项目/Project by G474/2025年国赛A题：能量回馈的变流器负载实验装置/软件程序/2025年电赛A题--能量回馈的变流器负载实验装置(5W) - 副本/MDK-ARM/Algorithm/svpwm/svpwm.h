#ifndef __SVPWM_H
#define __SVPWM_H

#include "arm_math.h"

#define PI               3.14159265359f
#define PI_3             1.0471975511f
#define PI_2             1.5707963267f
#define SQRT2            1.4142135623f
#define SQRT3            1.7320508075f
#define SQRT3_2          0.8660254037844386f
#define SQRT2_SQRT3      0.8164965809f
#define ONE_BY_SQRT3     0.57735026919f

typedef struct
{
    float32_t ta;
    float32_t tb;
    float32_t tc;
} SVPWM_T;

typedef enum
{
    SVPWM_BRIDGE_INVERTER = 0,   /* HRTIM E/A/B */
    SVPWM_BRIDGE_RECTIFIER = 1   /* HRTIM F/D/C */
} SVPWM_Bridge;

void clarke_transform(float32_t ua, float32_t ub, float32_t *v_alpha, float32_t *v_beta);
void inverse_clarke_transform(float32_t v_alpha, float32_t v_beta, float32_t *ua, float32_t *ub, float32_t *uc);
void park_transform(float32_t v_alpha, float32_t v_beta, float32_t theta, float32_t *v_d, float32_t *v_q);
void inverse_park_transform(float32_t v_d, float32_t v_q, float32_t theta, float32_t *v_alpha, float32_t *v_beta);

void svpwm_output_alpha_beta(float32_t v_alpha, float32_t v_beta, float32_t v_zero,
                             float32_t Udc, SVPWM_T *svpwm, SVPWM_Bridge bridge);
void dpwma_output_alpha_beta(float32_t v_alpha, float32_t v_beta, float32_t v_zero,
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
