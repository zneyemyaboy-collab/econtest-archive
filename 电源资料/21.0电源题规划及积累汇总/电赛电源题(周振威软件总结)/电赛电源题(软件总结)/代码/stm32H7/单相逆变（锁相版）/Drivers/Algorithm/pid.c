#include "pid.h"

void pi_init(PI_CONTROLLER *pi, float kp, float ki, float dt, float out_min, float out_max, float int_min, float int_max) 
{
    pi->kp = kp;
    pi->ki = ki;
    pi->dt = dt;
    pi->integral = 0.0f;
    pi->prev_error = 0.0f;
    pi->out_min = out_min;
    pi->out_max = out_max;
    pi->int_min = int_min;
    pi->int_max = int_max;
}


float pi_controller(PI_CONTROLLER *pi, float setpoint, float measurement) 
{
    float error = setpoint - measurement;
    float integral = pi->integral + error * pi->dt;

    // 限制积分器输出
    if (integral > pi->int_max) {
        integral = pi->int_max;
    } else if (integral < pi->int_min) {
        integral = pi->int_min;
    }

    float output = pi->kp * error + pi->ki * integral;

    // 限制控制器输出
    if (output > pi->out_max) {
        output = pi->out_max;
        integral = pi->integral; // 防止积分部分继续累积
    } else if (output < pi->out_min) {
        output = pi->out_min;
        integral = pi->integral; // 防止积分部分继续累积
    }

    pi->integral = integral; // 更新积分部分

    return output;
}

/******************************************************************************
		 函数说明：电压环初始化函数
		 入口数据：电压环PID结构体
		 返回值：  无
 *****************************************************************************/
void UPID_init(PID_TypeDef *p)
{
	p->kp = 1;
	p->ki = 0.001;
	p->kd = 0.000;
	p->initial_value = 24;
	p->L_different = 0;
	p->LL_different = 0;
}
/******************************************************************************
		 函数说明：电流环初始化函数
		 入口数据：电流环PID结构体
		 返回值：  无
 *****************************************************************************/
void IPID_init(PID_TypeDef *p)
{
	p->kp = 1;
	p->ki = 0.001;
	p->kd = 0.000;
	p->initial_value = 2;
	p->L_different = 0;
	p->LL_different = 0;
}
/******************************************************************************
		 函数说明：计算PID控制器的输出值，根据当前值和设定值，以及PID控制器的参数，计算PID控制器的输出
		 入口数据：PID结构体
		 返回值：  PID的值
 *****************************************************************************/
float PID_count(PID_TypeDef *p)
{
	float value;
	p->different = p->initial_value - p->current_value;

	value = (p->different - p->L_different) * p->kp + p->different * p->ki + p->kd * (p->different - 2 * p->L_different + p->LL_different);

	p->LL_different = p->L_different;
	
	p->L_different = p->different;

	return value;
}
