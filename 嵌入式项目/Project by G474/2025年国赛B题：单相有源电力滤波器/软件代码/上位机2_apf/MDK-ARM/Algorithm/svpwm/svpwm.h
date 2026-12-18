#ifndef __SVPWM_H
#define __SVPWM_H

#include "sys.h"  
#include "arm_math.h"
#include "main.h"

#define PI 3.14159265359
#define PI_3             1.0471975511
#define PI_2             1.5707963267
#define SQRT3            1.7320508075
#define SQRT3_2 0.8660254037844386
#define ONE_BY_SQRT3    0.57735026919f   // 1/¡Ì3
#define _constrain(amt,low,high) ((amt)<(low)?(low):((amt)>(high)?(high):(amt)))

typedef struct
{
    int sector;

    float32_t ta;
    float32_t tb;
    float32_t tc;
 
    float32_t Ts;
    float32_t t0;
    float32_t t1;
    float32_t t2;
    float32_t t3;
    float32_t t4;
    float32_t t5;
    float32_t t6;
    float32_t t7;
    
} SVPWM_T;

void clarke_transform(float32_t ua, float32_t ub, float32_t uc, float32_t *v_alpha, float32_t *v_beta);
void park_transform(float32_t v_alpha, float32_t v_beta, float32_t theta,float32_t *v_d, float32_t *v_q);
void inverse_clarke_transform(float32_t v_alpha, float32_t v_beta,float32_t *ua, float32_t *ub, float32_t *uc);
void inverse_park_transform(float32_t v_d, float32_t v_q, float32_t theta, float32_t *v_alpha, float32_t *v_beta);
void transform(float32_t current_a, float32_t current_b,float32_t current_c, float32_t theta,float32_t *current_Iq,float32_t *current_Id);

void svpwm(float32_t Ud, float32_t Uq, float32_t Theta,float32_t Udc,SVPWM_T *svpwm);
void svpwm_current(float32_t Id_target, float32_t Iq_target, float32_t Ia, float32_t Ib, float32_t Theta, float32_t Udc, SVPWM_T *svpwm, PID_CONTROLLER *PI_d, PID_CONTROLLER *PI_q);

float _electricalAngle(float shaft_angle, int pole_pairs);
float _electricalAngle2(float shaft_angle, int pole_pairs);

float _normalizeAngle(float angle);
#endif

