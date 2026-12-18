#ifndef __PI_CONTROL_H_
#define __PI_CONTROL_H_
#include "arm_math.h"
#include <stdbool.h>

#define _OUTMIN     -20  // 限制输出别名命令信号的最小值
#define _OUTMAX      20  // 限制输出别名命令信号的最大值
#define _ERRORMIN   -2  // 限制控制误差的最小值
#define _ERRORMAX    2  // 限制控制误差的最大值
#define _K_p 4
#define _K_i 1

typedef struct {
    float k_p;
    float k_i;
    float k_d;

    float u_i;
    float u;

    bool saturation_flag;
    float last_error;
    float u_max;
} PID;

void pid_init(PID *pid, float k_p, float k_i, float k_d, const float u_max);
float PI_control(float32_t ref, float32_t real);
float pid_calc(PID *pid, float32_t ref, float32_t real);


#endif
