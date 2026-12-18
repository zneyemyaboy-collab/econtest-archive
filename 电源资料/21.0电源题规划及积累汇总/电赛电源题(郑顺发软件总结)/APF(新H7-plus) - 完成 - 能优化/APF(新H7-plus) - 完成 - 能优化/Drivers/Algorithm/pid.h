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

typedef struct {
    float Kp;       // 比例增益
    float Kr;       // 谐振增益
    float wc;       // 截止频率（rad/s）
    float w0;       // 谐振频率（rad/s）
    float Ts;       // 采样时间（秒）
    float b0;       // 分子系数
    float a1;       // 分母系数 a1
    float a2;       // 分母系数 a2
    float e_prev1;  // e[n-1]
    float e_prev2;  // e[n-2]
    float y_prev1;  // y_resonant[n-1]
    float y_prev2;  // y_resonant[n-2]
	  float D0;
	float  cx0;
float  cx1;
float  cx2;
} QPRController;
void QPR_Init(QPRController *controller, float Kp, float Kr, float wc, float w0, float Ts);
float QPR_Update(QPRController *controller, float error);

void pi_init(PI_CONTROLLER *pi, float kp, float ki, float dt, float out_min, float out_max, float int_min, float int_max);
float pi_controller(PI_CONTROLLER *pi, float setpoint, float measurement);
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
#define Iloop_K 0.05f // L=1.6mH  Ts=1/20000  K= Ts/L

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
extern PI_CTRL_DATA_DEF vloop_pi;
extern PI_CTRL_DATA_DEF iloop_pi;

extern AC_DC_CTRL_DEF g_acdc_ctrlpar;
 
float PID_count(PID_TypeDef *p); //PID算法
void UPID_init(PID_TypeDef *p);      //初始化电压环数据
void IPID_init(PID_TypeDef *p);      //初始化电流环数据

#endif // __PI_H__
