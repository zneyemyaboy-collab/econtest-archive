#include "pid.h"
#include "OLED.h"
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
	40.0f,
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
    float32_t i_set = pi_func(&vloop_pi, ctrlpar->vbus_ref, ctrlpar->vbus);
    // 计算电流参考值
    float32_t iacr = ctrlpar->sintheta * i_set;
    // 计算电流误差
    float32_t Iac_err = iacr - ctrlpar->iac;
    // 定义母线电压和占空比变量
    float32_t Voz;
    float32_t D2;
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
	p->kp = 0.5;
	p->ki = 0.00;
	p->kd = 0.000;
	p->initial_value = 20;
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
	p->ki = 0.000;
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




//#define MAX_VOLTAGE    30.0
//#define MIN_VOLTAGE    0.0
//#define INITIAL_STEP   0.1   // 初始步长
//#define MIN_STEP       0.01  // 最小步长
//#define MAX_STEP       0.2   // 最大步长
//#define SLOPE_THRESHOLD 0.05 // 斜率阈值（接近MPP时触发步长衰减）

//float mppt_p_o(float voltage, float current) 
//{
//    static float Step_vary = INITIAL_STEP;
//    static float last_power = 0.0;
//    static float last_voltage = 12.0;  // 初始电压假设
//    static float last_slope = 0.0;     // 保存上一次斜率状态
//    
//    float current_voltage = last_voltage;
//    float power = voltage * current;

//    // 计算斜率 dP/dV = ΔP / ΔV
//    float delta_p = power - last_power;
//    float delta_v = voltage - last_voltage;
//    float slope = 0.0;

//    // 仅在电压变化时计算斜率（避免除零）
//    if (fabs(delta_v) > 0.15) 
//			{
//        slope = delta_p / delta_v;

//        // 根据斜率绝对值调整步长（核心逻辑）
//        if (fabs(slope) < SLOPE_THRESHOLD) 
//				{
//            // 接近MPP：指数衰减步长，减少振荡
//            Step_vary *= 0.9;  // 衰减因子可调
//        } 
//				else 
//				{
//            // 远离MPP：恢复初始步长，加快追踪
//            Step_vary = INITIAL_STEP;
//        }

//        // 限制步长范围
//        Step_vary = fmaxf(Step_vary, MIN_STEP);
//        Step_vary = fminf(Step_vary, MAX_STEP);
//    }

//    // 传统P&O逻辑（使用动态步长Step_vary）
//    if (power > last_power) 
//			{
//        if (voltage > last_voltage) 
//				{
//            current_voltage += Step_vary;  // 功率↑且电压↑ → 继续增加电压
//        } 
//				else
//				{
//            current_voltage -= Step_vary;  // 功率↑但电压↓ → 继续减少电压
//        }
//			} 
//			else
//			{
//        if (voltage > last_voltage) 
//				{
//            current_voltage -= Step_vary;  // 功率↓且电压↑ → 反向减少电压
//        } 
//				else 
//				{
//            current_voltage += Step_vary;  // 功率↓且电压↓ → 反向增加电压
//        }
//    }

//    // 电压限幅
//    current_voltage = fmaxf(fminf(current_voltage, MAX_VOLTAGE), MIN_VOLTAGE);

//    // 更新历史状态
//    last_voltage = voltage;
//    last_power = power;
//    last_slope = slope;

//    return current_voltage;  // 返回目标电压
//}

#define MAX_VOLTAGE  40.0
#define MIN_VOLTAGE  0.0
//定步长
float mppt_p_o(float voltage,float current) 
{
		static float Step_vary = 0.02;
    static float last_power = 0.0;
    static float last_voltage = 0.0;
    float current_voltage = last_voltage;
    float power;


   power = voltage * current;
				
		if(power == last_power )
			{
				return voltage;
			}
    else if (power > last_power) //功率为正
			{
        if (voltage > last_voltage)//电压为正
				{
            current_voltage += Step_vary;
        }
				else //电压为负
				{
            current_voltage -= Step_vary;
        }
			} 
		else
			//功率为负
				{
        if (voltage > last_voltage) //电压为正
				{
            current_voltage -= Step_vary;
        }
				else//电压为负
				{
           current_voltage += Step_vary;
        }
    }

    if (current_voltage > MAX_VOLTAGE) current_voltage = MAX_VOLTAGE;
    if (current_voltage < MIN_VOLTAGE) current_voltage = MIN_VOLTAGE;


    last_voltage = voltage;
    last_power = power;
		
		return current_voltage;//返回参考电压
}



