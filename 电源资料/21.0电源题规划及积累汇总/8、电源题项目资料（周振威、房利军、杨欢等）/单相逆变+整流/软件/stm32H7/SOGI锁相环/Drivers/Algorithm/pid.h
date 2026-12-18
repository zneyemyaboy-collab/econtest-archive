#ifndef __PID_H__
#define __PID_H__

typedef struct {
    float kp;       // 比例系数
    float ki;       // 积分系数
    float dt;       // 采样时间
    float integral; // 积分部分
    float prev_error; // 前一时刻的误差
    float out_min;  // 输出最小值
    float out_max;  // 输出最大值
    float int_min;  // 积分最小值
    float int_max;  // 积分最大值
} PI_CONTROLLER;


void pi_init(PI_CONTROLLER *pi, float kp, float ki, float dt, float out_min, float out_max, float int_min, float int_max);
float pi_controller(PI_CONTROLLER *pi, float setpoint, float measurement);

#endif // __PI_H__
