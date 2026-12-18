#ifndef __PID_H__
#define __PID_H__

/*******************************************************位置式PID*********************************************/
typedef struct {
    float kp;        // 比例增益
    float ki;        // 积分增益
    float kd;        // 微分增益
    float integral;  // 积分项
    float previous_error; // 上一个误差
    float dt;        // 时间步长
    float int_max;   // 积分最大限制
    float int_min;   // 积分最小限制
    float out_max;   // 输出最大限制
    float out_min;   // 输出最小限制
} PID_CONTROLLER;

void pid_init(PID_CONTROLLER *pid, float kp, float ki, float kd, float dt, float out_min, float out_max, float int_min, float int_max);
float pid_controller(PID_CONTROLLER *pid, float setpoint, float measurement);

/*******************************************************增量式PID*********************************************/
#define VLOOP_KP 0.1f
#define VLOOP_KI 0.00005f // 增加可以减小过冲0.5-1.0，减小可以减少低频纹波
#define Vloop_UP 40.0f
#define Vloop_LOW -40.0f

#define ILOOP_KP 0.5f
#define ILOOP_KI 0.00005f // 增加可以减小过冲0.5-1.0，减小可以减少低频纹波
#define Iloop_UP 40.0f
#define Iloop_LOW -40.0f

#define Iloop_K 0.1f // L=1.6mH  Ts=1/20000  K= Ts/L

typedef struct PI_CTRL_DATA_TAG
{
	float Out;	// 输出：控制器输出
	float Kp;	  // 参数：比例环节增益
	float Ki;  	// 参数：积分环节增益
	float Umax; // 参数：输出上限
	float Umin; // 参数：输出下限
	float up;	  // 数据：比例环节输出
	float ui;	  // 数据：积分环节输出
	float temp_p;    // 临时变量：比例环节计算中间值
	float temp_imax; // 临时变量：积分环节上限计算中间值
	float temp_imin; // 临时变量：积分环节下限计算中间值
} PI_CTRL_DATA_DEF;

typedef struct AC_DC_CTRL_TAG
{
	float vbus;		  // 母线电压实时值
	float vbus_ref; // 母线电压参考
	float iac;		  // 电网输入电流
	float vac;		  // 电网电压实时值
	float vbus_f;
	float sintheta; // 电网单位正弦电压实时值 （sin(wt)）
	float ctrl_vol; 
} AC_DC_CTRL_DEF;
typedef struct _PID
{
	float kp;								        // 输入比例
	float ki;								        // 输入积分
	float kd;								        // 输入微分
	float initial_value;					  // 初始输出电压（AD采样值）//用于校准给定输出电压;默认160
	float current_value;					  // 当前值
	float different, L_different, LL_different; // 误差值,EK,EK-1,EK-2
} PID_TypeDef;
float pi_func(PI_CTRL_DATA_DEF *pi, float ref, float fbk);
float acdc_bidirect_ctrl(AC_DC_CTRL_DEF *ctrlpar, float va);
void pi_clear(PI_CTRL_DATA_DEF *pi);
void UPID_init(PID_TypeDef *p);
extern PI_CTRL_DATA_DEF vloop_pi;
extern PI_CTRL_DATA_DEF iloop_pi;
extern PI_CTRL_DATA_DEF vloop_pi1;
extern PI_CTRL_DATA_DEF iloop_pi1;
extern PI_CTRL_DATA_DEF vloop;
float PID_count(PID_TypeDef *p);
#endif // __PI_H__
