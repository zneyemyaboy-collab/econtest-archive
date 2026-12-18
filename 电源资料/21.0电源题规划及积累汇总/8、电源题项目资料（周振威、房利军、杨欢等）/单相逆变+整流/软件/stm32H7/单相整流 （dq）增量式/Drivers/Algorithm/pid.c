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


PID_TypeDef  PllLoop;

void PID_Init(void)    //PID参数初始化
{
	 PllLoop.Kp = 2;
	 PllLoop.Ki = 0.03;
	 PllLoop.Result_max = 5000;
	 PllLoop.Result_min = -5000;	
}

/*************************************************************************
函数功能：增量PID控制器
入口参数:PID名称，测量值，目标值
返回  值：计算结果
根据增量式离散PID公式 
dac+=Kp[e（k）-e(k-1)]+Ki*e(k)+Kd[e(k)-2e(k-1)+e(k-2)]
e(k)代表本次偏差 
e(k-1)代表上一次的偏差  以此类推 
Result代表增量输出
Dac+=Kp[e（k）-e(k-1)]+Ki*e(k)
**************************************************************************/
float Incremental_PID(PID_TypeDef *PID,float Measured,float Target)
{	
	 PID->Bias = Target - Measured;                                                          //计算偏差
	 PID->Result += PID->Kp * (PID->Bias - PID->Now_bias)
	 + PID->Ki * PID->Bias + PID->Kd * (PID->Bias - 2 * PID->Now_bias + PID->Previous_bias);  //增量式PID控制器
	 PID->Previous_bias=PID->Now_bias;                                                       //保存上次偏差
	 PID->Now_bias=PID->Bias;	                                                               //保存本次偏差 
	 if( PID->Result> PID->Result_max)       PID->Result= PID->Result_max;                   //输出限幅
	 else if( PID->Result< PID->Result_min)  PID->Result = PID->Result_min;
	 return PID->Result;  	
}
