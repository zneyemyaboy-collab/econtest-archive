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

typedef struct _PID
{
	float kp;								        // 输入比例
	float ki;								        // 输入积分
	float kd;								        // 输入微分
	float initial_value;					  // 初始输出电压（AD采样值）//用于校准给定输出电压;默认160
	float current_value;					  // 当前值
	float different, L_different, LL_different; // 误差值,EK,EK-1,EK-2
} PID_TypeDef;


float PID_count(PID_TypeDef *p); //PID算法
void UPID_init(PID_TypeDef *p);      //初始化电压环数据
void IPID_init(PID_TypeDef *p);      //初始化电流环数据

#endif // __PI_H__
