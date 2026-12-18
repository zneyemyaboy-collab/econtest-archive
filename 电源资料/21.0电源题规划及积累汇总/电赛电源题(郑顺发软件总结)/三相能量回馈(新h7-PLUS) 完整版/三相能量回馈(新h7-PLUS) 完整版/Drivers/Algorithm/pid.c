#include "pid.h"

/*******************************************************位置式PID*********************************************/
void pid_init(PID_CONTROLLER *pid, float kp, float ki, float kd, float dt, float out_min, float out_max, float int_min, float int_max) 
{
    pid->kp = kp;
    pid->ki = ki;
    pid->kd = kd; // 初始化微分增益
    pid->dt = dt;
    pid->integral = 0.0f;
    pid->previous_error = 0.0f;
    pid->out_min = out_min;
    pid->out_max = out_max;
    pid->int_min = int_min;
    pid->int_max = int_max;
}
float PID_count(PID_TypeDef *p)
{
	float value;
	p->different = p->initial_value - p->current_value;

	value = (p->different - p->L_different) * p->kp + p->different * p->ki + p->kd * (p->different - 2 * p->L_different + p->LL_different);

	p->LL_different = p->L_different;
	
	p->L_different = p->different;

	return value;
}

float pid_controller(PID_CONTROLLER *pid, float setpoint, float measurement) 
{
    float error = setpoint - measurement;
    pid->integral += error * pid->dt;

    // 限制积分器输出
    if (pid->integral > pid->int_max) 
		{
        pid->integral = pid->int_max;
    } 
		else if (pid->integral < pid->int_min) 
		{
        pid->integral = pid->int_min;
    }

    float derivative = (error - pid->previous_error) / pid->dt;
    float output = pid->kp * error + pid->ki * pid->integral + pid->kd * derivative;

    // 限制控制器输出
    if (output > pid->out_max) 
		{
        output = pid->out_max;
        // 抗积分饱和
        pid->integral -= error * pid->dt; // 纠正积分项以防止继续累积
    } 
		else if (output < pid->out_min) 
		{
        output = pid->out_min;
        // 抗积分饱和
        pid->integral -= error * pid->dt; // 纠正积分项以防止继续累积
    }

    pid->previous_error = error; // 更新之前的误差

    return output;
}


/*******************************************************增量式PID*********************************************/

// 电压环
PI_CTRL_DATA_DEF vloop_pi = {
	0, 
	VLOOP_KP,
	VLOOP_KI,
	Vloop_UP, 
	Vloop_LOW, 
	0,
	0,
	0,
	0,
	0
};
PI_CTRL_DATA_DEF vloop_pi1 = {
	0, 
	0.001,
	0.00001,
	3, 
	-20, 
	0,
	0,
	0,
	0,
	0
};
// 电流环
PI_CTRL_DATA_DEF iloop_pi = {
	0, 
	ILOOP_KP,
	ILOOP_KI,
	Iloop_UP,  
	Iloop_LOW, 
	0,
	0,
	0,
	0,
	0
};
PI_CTRL_DATA_DEF iloop_pi1 = {
	0, 
	1.0,
	0.0001,
	10,  
	0, 
	0,
	0,
	0,
	0,
	0
};
PI_CTRL_DATA_DEF vloop= {
	0, 
	0.05,
	0.00001,
	4,  
	-25, 
	0,
	0,
	0,
	0,
	0
};

float pi_func(PI_CTRL_DATA_DEF *pi, float ref, float fbk)
{

	/* proportional term */
	pi->up = ref - fbk;

	/* integral term */
	pi->ui = (pi->Ki * pi->up) + pi->ui;

	pi->temp_p = pi->up * pi->Kp;

	pi->temp_imax = pi->Umax - pi->temp_p;
	pi->temp_imin = pi->Umin - pi->temp_p;

	// 积分抗饱和
	if (pi->ui < pi->temp_imin)
		pi->ui = pi->temp_imin;
	if (pi->ui > pi->temp_imax)
		pi->ui = pi->temp_imax;

	/* control output */
	pi->Out = pi->temp_p + pi->ui;

	if (pi->Out < pi->Umin)
		pi->Out = pi->Umin;
	if (pi->Out > pi->Umax)
		pi->Out = pi->Umax;

	return (pi->Out);
}
void pi_clear(PI_CTRL_DATA_DEF *pi)
{
	pi->ui=0;
}
void UPID_init(PID_TypeDef *p)
{
	p->kp = 0.1;
	p->ki = 0.00001;
	p->kd = 0.000;
	p->initial_value = 32;
	p->L_different = 0;
	p->LL_different = 0;
}
