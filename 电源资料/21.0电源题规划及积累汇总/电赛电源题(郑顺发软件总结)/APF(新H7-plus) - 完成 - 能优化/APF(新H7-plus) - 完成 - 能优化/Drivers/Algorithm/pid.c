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
	p->kp = 0.05;
	p->ki = 0.00001; 
	p->kd = 0.000;
	p->initial_value = 28.0f;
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
	p->kp = 0.2;
	p->ki = 0.00001;
	p->kd = 0.000;
	p->initial_value = 2.76;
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
 controller->cx0=(4.0*controller->Kp + controller->Ts*controller->Ts*controller->Kp*controller->w0*controller->w0 + 
	4.0*controller->Ts*controller->Kp*controller->wc + 4.0*controller->Ts*controller->Kr*controller->wc)/
	(controller->Ts*controller->Ts*controller->w0*controller->w0 + 4.0*controller->wc*controller->Ts + 4.0);
 controller->cx1=(2.0*controller->Kp*controller->Ts*controller->Ts*controller->w0*controller->w0 - 8.0*controller->Kp)/
	(controller->Ts*controller->Ts*controller->w0*controller->w0 + 4.0*controller->wc*controller->Ts + 4.0);
 controller->cx2=(4.0*controller->Kp+controller->Ts*controller->Ts*controller->Kp*controller->w0*controller->w0
	- 4.0*controller->Ts*controller->Kp*controller->wc - 4.0*controller->Ts*controller->Kr*controller->wc)/
	(controller->Ts*controller->Ts*controller->w0*controller->w0 + 4.0*controller->wc*controller->Ts + 4.0);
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
float acdc_bidirect_ctrl(AC_DC_CTRL_DEF *ctrlpar, float va)
{
    // 调用PI控制函数，计算电流设定值
    float i_set = pi_func(&vloop_pi, ctrlpar->vbus_ref, ctrlpar->vbus);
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
    D2 = ctrlpar->vac / Voz - (Iac_err)*ctrlpar->vbus_f/ (Voz );
    // D2 = (ctrlpar->vac * Iloop_K - Iac_err) / (Voz * Iloop_K);
    // 返回计算得到的占空比
    return D2;
}
AC_DC_CTRL_DEF g_acdc_ctrlpar = {
	0,
	54.0f,
	0,
	0,
	0,
	0,
};
PI_CTRL_DATA_DEF vloop_pi = {
	0, 
	0.001f,
	0.00001f,
	20.0f, 
	-20.0f, 
	0,
	0,
	0,
	0,
	0
};
PI_CTRL_DATA_DEF iloop_pi = {
	0, 
	0.22f,
	0.00001f,
	1.0f, 
	-1.0f, 
	0,
	0,
	0,
	0,
	0
};
#define VLOOP_KP 0.05f
#define VLOOP_KI 0.00001f // 增加可以减小过冲0.5-1.0，减小可以减少低频纹波
#define Vloop_UP 4.3f
#define Vloop_LOW -4.0f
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