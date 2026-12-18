#ifndef __PID_H__
#define __PID_H__

#include "sys.h"
#include "arm_math.h"

/*******************************************************位置式PID*********************************************/
typedef struct {
    float32_t kp;        // 比例增益
    float32_t ki;        // 积分增益
    float32_t kd;        // 微分增益
    float32_t integral;  // 积分项
    float32_t previous_error; // 上一个误差
    float32_t dt;        // 时间步长
    float32_t int_max;   // 积分最大限制
    float32_t int_min;   // 积分最小限制
    float32_t out_max;   // 输出最大限制
    float32_t out_min;   // 输出最小限制
} PID_CONTROLLER;

void pid_init(PID_CONTROLLER *pid, float32_t kp, float32_t ki, float32_t kd, float32_t dt, float32_t out_min, float32_t out_max, float32_t int_min, float32_t int_max);
float32_t pid_controller(PID_CONTROLLER *pid, float32_t setpoint, float32_t measurement);

/*******************************************************增量式PID*********************************************/
#define VLOOP_KP 0.7f
#define VLOOP_KI 0.0001f // 增加可以减小过冲0.5-1.0，减小可以减少低频纹波
#define Vloop_UP 4.3f
#define Vloop_LOW -4.3f

#define ILOOP_KP 1.0f
#define ILOOP_KI 0.01f // 增加可以减小过冲0.5-1.0，减小可以减少低频纹波
#define Iloop_UP 50.0f
#define Iloop_LOW -50.0f

#define Iloop_K 8 // L=1.6mH  Ts=1/20000  K= Ts/L

typedef struct PI_CTRL_DATA_TAG
{
	float32_t Out;	// 输出：控制器输出
	float32_t Kp;	  // 参数：比例环节增益
	float32_t Ki;  	// 参数：积分环节增益
	float32_t Umax; // 参数：输出上限
	float32_t Umin; // 参数：输出下限
	float32_t up;	  // 数据：比例环节输出
	float32_t ui;	  // 数据：积分环节输出
	float32_t temp_p;    // 临时变量：比例环节计算中间值
	float32_t temp_imax; // 临时变量：积分环节上限计算中间值
	float32_t temp_imin; // 临时变量：积分环节下限计算中间值
} PI_CTRL_DATA_DEF;

typedef struct AC_DC_CTRL_TAG
{
	float32_t vbus;		  // 母线电压实时值
	float32_t vbus_ref; // 母线电压参考
	float32_t iac;		  // 电网输入电流
	float32_t vac;		  // 电网电压实时值
	float32_t vbus_f;
	float32_t sintheta; // 电网单位正弦电压实时值 （sin(wt)）
	float32_t ctrl_vol; 
} AC_DC_CTRL_DEF;

float32_t pi_func(PI_CTRL_DATA_DEF *pi, float32_t ref, float32_t fbk);
float32_t acdc_bidirect_ctrl(AC_DC_CTRL_DEF *ctrlpar, float32_t va);

extern PI_CTRL_DATA_DEF vloop_pi;
extern PI_CTRL_DATA_DEF iloop_pi;
extern AC_DC_CTRL_DEF g_acdc_ctrlpar;


typedef struct _PID
{
	float32_t kp;								        // 输入比例
	float32_t ki;								        // 输入积分
	float32_t kd;								        // 输入微分
	float32_t initial_value;					  // 初始输出电压（AD采样值）//用于校准给定输出电压;默认160
	float32_t current_value;					  // 当前值
	float32_t different, L_different, LL_different; // 误差值,EK,EK-1,EK-2
} PID_TypeDef;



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


typedef struct _PI
{
    float32_t P;             
    float32_t I;             
    float32_t OutputMax;      
    float32_t OutputMin;    
    float32_t LastError;    
    float32_t Output;    
} PI_TypeDef;


typedef struct {
    float32_t P;         // 比例系数
    float32_t I;         // 积分系数
    float32_t D;         // 微分系数
    float32_t LastError; // 上一次误差
    float32_t PrevError; // 前一次误差
    float32_t Output;    // 当前输出
    float32_t OutputMax; // 最大输出
    float32_t OutputMin; // 最小输出
} PID_TypeDef_1;



float32_t PID_count(PID_TypeDef *p); //PID算法
void UPID_init(PID_TypeDef *p);      //初始化电压环数据
void IPID_init(PID_TypeDef *p);      //初始化电流环数据
void duty1_PID_init(PID_TypeDef *p);
void acacI_PID_init(PID_TypeDef *p);
void acacI_PID_init(PID_TypeDef *p);
 void PID_1_Init(PID_TypeDef_1 *pid,float32_t Kp,float32_t Ki,float Kd,float32_t max,float32_t min);
void PID_1_clc(PID_TypeDef_1 *pid);
float32_t PIDCal(PID_TypeDef_1 *pid, float32_t NowValue, float32_t AimValue) ;
#endif // __PI_H__
