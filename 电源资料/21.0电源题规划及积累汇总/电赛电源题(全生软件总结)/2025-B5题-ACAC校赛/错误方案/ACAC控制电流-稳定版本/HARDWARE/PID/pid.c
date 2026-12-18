#include "pid.h"

/*******************************************************位置式PID*********************************************/
void pid_init(PID_CONTROLLER *pid, float32_t kp, float32_t ki, float32_t kd, float32_t dt, float32_t out_min, float32_t out_max, float32_t int_min, float32_t int_max) 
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


float32_t pid_controller(PID_CONTROLLER *pid, float32_t setpoint, float32_t measurement) 
{
    float32_t error = setpoint - measurement;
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

    float32_t derivative = (error - pid->previous_error) / pid->dt;
    float32_t output = pid->kp * error + pid->ki * pid->integral + pid->kd * derivative;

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


 void PID_1_Init(PID_TypeDef_1 *pid,float32_t Kp,float32_t Ki,float Kd,float32_t max,float32_t min)
 {
     pid->P=Kp;
     pid->I=Ki;
	   pid->D=Kd;
     pid->OutputMax=max;
     pid->OutputMin=min;
 }

 void PID_1_clc(PID_TypeDef_1 *pid)
 {
     pid->P=0;
     pid->I=0;
	   pid->D=0;
     pid->OutputMax=0;
     pid->OutputMin=0;
     pid->LastError=0;
     pid->Output=0;
 }
 
float32_t PIDCal(PID_TypeDef_1 *pid, float32_t NowValue, float32_t AimValue)     
{
    float32_t iError;                       
    float32_t cal;                          
    float32_t dError; // 新增的微分误差变量

    iError = AimValue - NowValue; // 当前误差
    dError = iError - pid->LastError; // 微分误差

    // 计算增量控制输出，包括P、I和D项
    cal = (pid->P * dError) + (pid->I * iError) + (pid->D * (dError - pid->PrevError));
    
    // 更新误差值
    pid->PrevError = pid->LastError; // 保存上一次误差
    pid->LastError = iError;

    // 计算总输出
    pid->Output -= cal;

    // 限制输出范围
    pid->Output = pid->Output > pid->OutputMax ? pid->OutputMax : pid->Output;  
    pid->Output = pid->Output < pid->OutputMin ? pid->OutputMin : pid->Output; 

    return pid->Output;                  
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

AC_DC_CTRL_DEF g_acdc_ctrlpar = {
	0,
	50.0f,
	0,
	0,
	0,
	0,
};

float32_t pi_func(PI_CTRL_DATA_DEF *pi, float32_t ref, float32_t fbk)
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

float32_t acdc_bidirect_ctrl(AC_DC_CTRL_DEF *ctrlpar, float32_t va)
{
    // 调用PI控制函数，计算电流设定值
    float i_set =pi_func(&vloop_pi, ctrlpar->vbus_ref, ctrlpar->vbus);
    // 计算电流参考值
    float iacr = ctrlpar->sintheta * i_set;
    // 计算电流误差
    float Iac_err = iacr - ctrlpar->iac;
    // 定义母线电压和占空比变量
    float Voz;
    float D2;
    // 获取母线电压
    Voz = ctrlpar->vbus; 
    // 直接计算占空比
    D2 = ctrlpar->vac / Voz - (Iac_err) / (Voz * Iloop_K);
    // D2 = (ctrlpar->vac * Iloop_K - Iac_err) / (Voz * Iloop_K);
    // 返回计算得到的占空比
    return D2;
}


/******************************************************************************
		 函数说明：电压环初始化函数
		 入口数据：电压环PID结构体
		 返回值：  无
 *****************************************************************************/
void UPID_init(PID_TypeDef *p)
{
	p->kp = 0.005;
	p->ki = 0.00;
	p->kd = 0.000;
	p->initial_value = 40;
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
	p->kp = 5;
	p->ki = 0.0005;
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
float32_t PID_count(PID_TypeDef *p)
{
	float32_t value;
	p->different = p->initial_value - p->current_value;

	value = (p->different - p->L_different) * p->kp + p->different * p->ki + p->kd * (p->different - 2 * p->L_different + p->LL_different);

	p->LL_different = p->L_different;
	
	p->L_different = p->different;

	return value;
}
void QPR_Init(QPRController *controller, float Kp, float Kr, float wc, float w0, float Ts) 
{
                      
    controller->Kp = Kp;
    controller->Kr = Kr;
    controller->wc = wc;
    controller->w0 = w0;
    controller->Ts = Ts;

    // 计算离散化系数
    float Ts_sq = Ts * Ts;
    controller->D0 = 4.0f / Ts_sq + 4.0f * wc / Ts + w0 * w0;
    

    controller->a1 = (-8.0f / Ts_sq + 2.0f * w0 * w0) / controller->D0;
    controller->a2 = (4.0f / Ts_sq - 4.0f * wc / Ts + w0 * w0) / controller->D0;
controller->cx0=(4.0*controller->Kp + controller->Ts*controller->Ts*controller->Kp*controller->w0*controller->w0 + 
	4.0*controller->Ts*controller->Kp*controller->wc + 4.0*controller->Ts*controller->Kr*controller->wc)/
	(controller->Ts*controller->Ts*controller->w0*controller->w0 + 4.0*controller->wc*controller->Ts + 4.0);
 controller->cx1=(2.0*controller->Kp*controller->Ts*controller->Ts*controller->w0*controller->w0 - 8.0*controller->Kp)/
	(controller->Ts*controller->Ts*controller->w0*controller->w0 + 4.0*controller->wc*controller->Ts + 4.0);
 controller->cx2=(4.0*controller->Kp+controller->Ts*controller->Ts*controller->Kp*controller->w0*controller->w0
	- 4.0*controller->Ts*controller->Kp*controller->wc - 4.0*controller->Ts*controller->Kr*controller->wc)/
	(controller->Ts*controller->Ts*controller->w0*controller->w0 + 4.0*controller->wc*controller->Ts + 4.0);
    // 初始化状态变量
    controller->e_prev1 = 0.0f;
    controller->e_prev2 = 0.0f;
    controller->y_prev1 = 0.0f;
    controller->y_prev2 = 0.0f;
}

// 更新QPR控制器并返回输出
float QPR_Update(QPRController *controller, float error) 
{
    // 计算谐振部分输出    

//	controller->b0 = (4.0f * controller->Kr * controller->wc) / (controller->Ts * controller->D0);
 
    float y_resonant = -(controller->a1)*(controller->y_prev1) - controller->a2*(controller->y_prev2) + controller->cx0*(error) + controller->cx1*(controller->e_prev1) + controller->cx2*(controller->e_prev2);

    // 总输出 = 比例项 + 谐振项
    float output =  y_resonant;

    // 更新误差状态
    controller->e_prev2 = controller->e_prev1;
    controller->e_prev1 = error;

    // 更新谐振输出状态
    controller->y_prev2 = controller->y_prev1;
    controller->y_prev1 = y_resonant;

    return output;
}
void duty1_PID_init(PID_TypeDef *p)
{
	p->kp = 0.08;
	p->ki = 0.0001;
	p->kd = 0.000;
	p->initial_value = 30;
	p->L_different = 0;
	p->LL_different = 0;
}
void acacI_PID_init(PID_TypeDef *p)
{
	p->kp = 0.2;
	p->ki = 0.00023000;
	p->kd = 0.0000;
	p->initial_value = 1;
	p->L_different = 0;
	p->LL_different = 0;
}

