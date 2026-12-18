#ifndef __PFC_H
#define __PFC_H

#include "sys.h"
#include "math.h"
#include "arm_math.h"
#ifndef M_PI
#define M_PI 3.1415926
#endif

#define FSW 20e3

#define ssrf_ts 1 / FSW
/* SOGI锁相环PI：kp=1.007/ki=0.006 为实测可用的基线值（带宽约25Hz，阻尼比0.67）。
 * 备选慢速参数 kp=0.5/ki=0.0015（带宽约13Hz，阻尼比不变）：理论上可减小电网谐波
 * 抖动进相位基准、改善低PF时的电流基准纯净度——未经上板单独验证，
 * 想试请只改这两个宏、其他都不动，单变量对比。 */
#define ssrf_kp 1.007f
#define sser_ki 0.006f
#define ssrf_up_limt 63
#define ssrf_low_limt 43
#define value_2pi 6.2831853f   /* float字面量：避免ISR内锁相环被提升为软件double运算 */

//[0.003405429629029,0,-0.003405429629029]
//[0.010982881827120,0,-0.010982881827120]
#define SIGO_U_GAIN 1
#define SIGO_U_B0 0.010982881827120 
#define SIGO_U_B1 0
#define SIGO_U_B2 -0.010982881827120

//[1,-1.993165860418354,0.993189140741942]
//[1,-1.977790221205283,0.978034236345759]
#define SIGO_U_A1 -1.977790221205283
#define SIGO_U_A2 0.978034236345759

// qu 系数 [8.229594388365577e-06,1.645918877673115e-05,8.229594388365577e-06]
//[8.625935215831610e-05,1.725187043166322e-04,8.625935215831610e-05]
#define SIGO_QU_GAIN 1.0e-03 
#define SIGO_QU_B0 0.08625935215831610
#define SIGO_QU_B1 0.1725187043166322
#define SIGO_QU_B2 0.08625935215831610

// q 系数  [1,-1.993165860418354,0.993189140741942]
//[1,-1.977790221205283,0.978034236345759]
#define SIGO_QU_A1 -1.977790221205283
#define SIGO_QU_A2 0.978034236345759
//
// 常量数据定义
//
typedef struct DIS_2ORDER_TF_COEF_TAG
{
    float gain;
    float B0;
    float B1;
    float B2;
    float A1;
    float A2;
} DIS_2ORDER_TF_COEF_DEF;

typedef struct DIS_2ORDER_TF_DATA_TAG
{
    float output;
    float w0;
    float w1;
    float w2;
} DIS_2ORDER_TF_DATA_DEF;

//
// SOGI PLL 数据结构体
//
typedef struct SOGI_PLL_DATA_STRUCT_TAG
{
    float ac_u;
    float ac_qu;
    float u_q;
    float u_d;
    float theta;
    float theta_1;
    float cos_theta;
    float sin_theta;
    float grid_freq;
    float pll_freq_out;
    float delta_t;

    DIS_2ORDER_TF_COEF_DEF sogi_u_coeff;
    DIS_2ORDER_TF_DATA_DEF sogi_u_data;

    DIS_2ORDER_TF_COEF_DEF sogi_qu_coeff;
    DIS_2ORDER_TF_DATA_DEF sogi_qu_data;

    float spll_kp;
    float spll_ki;
    float spll_integrator;
    float spll_freq_min_limt;
    float spp_freq_max_limt;
		
} SOGI_PLL_DATA_DEF;

void sogi_pll_init(SOGI_PLL_DATA_DEF *spll_obj, float grid_freq, float ts);
float discrete_2order_tf(const float input, DIS_2ORDER_TF_COEF_DEF *coeff, DIS_2ORDER_TF_DATA_DEF *data);
void spll_sogi_func(SOGI_PLL_DATA_DEF *spll_obj, float grid_volt_sen);
/* 2026-07-28 清理：spll_sogi_PF（旧的PF移相锁相方案，已被 ip/iq 基准合成取代）
 * 与 cac_rms_* 八个复制粘贴的RMS函数（已被 MeterChannel 取代）均为零调用，已删除 */
#endif
