#ifndef __SVPWM_H
#define __SVPWM_H

#include "sys.h"  
#include "arm_math.h"

#define PI 3.14159265359
#define SQRT3_2 0.8660254037844386
#define TRIG_TABLE_SIZE 400 // 400点表对应0-2π

extern float32_t sin_table[TRIG_TABLE_SIZE];
extern float32_t cos_table[TRIG_TABLE_SIZE];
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
void init_trig_tables() ;
void get_trig_values_by_index(uint16_t index, float32_t* sin_val, float32_t* cos_val) ;
void clarke_transform(float32_t ua, float32_t ub, float32_t uc, float32_t *v_alpha, float32_t *v_beta);
void park_transform(float32_t v_alpha, float32_t v_beta, uint16_t theta_idx,float32_t *v_d, float32_t *v_q);
void inverse_clarke_transform(float32_t v_alpha, float32_t v_beta,float32_t *ua, float32_t *ub, float32_t *uc);
void inverse_park_transform(float32_t v_d, float32_t v_q, uint16_t theta_idx, float32_t *v_alpha, float32_t *v_beta);
void transform(float32_t current_a, float32_t current_b,float32_t current_c, uint16_t theta_idx,float32_t *current_Iq,float32_t *current_Id);
void svpwm(float32_t Ud, float32_t Uq, uint16_t theta_idx,float32_t Udc,SVPWM_T *svpwm);

#endif

