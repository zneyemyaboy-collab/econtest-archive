#ifndef __PR_H
#define __PR_H

#include "arm_math.h"

#define value_2pi 2*3.1415926

typedef struct {
    float32_t Kp;       // 比例增益
    float32_t Kr;       // 谐振增益
    float32_t wc;       // 截止频率（rad/s）
    float32_t w0;       // 谐振频率（rad/s）
    float32_t Ts;       // 采样时间（秒）
    float32_t b0;       // 分子系数
    float32_t a1;       // 分母系数 a1
    float32_t a2;       // 分母系数 a2
    float32_t e_prev1;  // e[n-1]
    float32_t e_prev2;  // e[n-2]
    float32_t y_prev1;  // y_resonant[n-1]
    float32_t y_prev2;  // y_resonant[n-2]
  	float32_t D0;
	  float32_t cx0;
    float32_t cx1;
    float32_t cx2;
} QPRController;

void QPR_Init(QPRController *controller, float32_t Kp, float32_t Kr, float32_t wc, float32_t w0, float32_t Ts);
float32_t QPR_Update(QPRController *controller, float32_t NowValue, float32_t AimValue);

#endif