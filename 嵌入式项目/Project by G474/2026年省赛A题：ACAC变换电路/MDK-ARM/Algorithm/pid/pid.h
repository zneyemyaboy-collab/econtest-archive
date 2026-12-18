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
	
	float32_t Id_Current;
	float32_t Iq_Current;
	
	//滤波变量
	float32_t Id_filtered;      // 滤波后的d轴电流
    float32_t Iq_filtered;      // 滤波后的q轴电流
    float32_t filter_alpha;      // 滤波系数（0-1）
} PID_CONTROLLER;

void pid_init(PID_CONTROLLER *pid);

float32_t low_pass_filter(float32_t input, float32_t *filtered, float32_t alpha);

float32_t pid_controller(PID_CONTROLLER *pid, float32_t setpoint, float32_t measurement);

/* 运行时更新输出/积分限幅（同时改 out 和 int 四个限幅）。
 * 用途：当真实执行限幅是动态的（例如 PFC 电压外环的电流上限 = 7A×PF），
 * 必须把它告诉 PID，抗饱和才看得见——只在外面 clampf 输出会造成积分饱卷，
 * 限流/卸载切换时母线过冲或欠压拖尾。
 * 调用示例（20kHz 中断内、调用 pid_controller 之前）：
 *     pid_set_limits(&PID_UDC, 0.0f, IS_PEAK_LIMIT_A * PF);
 *     ip_cmd = pid_controller(&PID_UDC, Udc_target, Udc_ctrl);
 */
void pid_set_limits(PID_CONTROLLER *pid, float32_t out_min, float32_t out_max);

/* 运行时/初始化后覆盖增益（默认值在 pid_init 里）。
 * 调用示例：pid_set_gains(&PID_UDC, UDC_LOOP_KP, UDC_LOOP_KI); */
void pid_set_gains(PID_CONTROLLER *pid, float32_t kp, float32_t ki);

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


float32_t PID_count(PID_TypeDef *p); //PID算法
void UPID_init(PID_TypeDef *p);      //初始化电压环数据
void IPID_init(PID_TypeDef *p);      //初始化电流环数据
void PI_Init(PI_CTRL_DATA_DEF *pi, float Kp, float Ki, float Umax, float Umin);

#endif // __PI_H__
