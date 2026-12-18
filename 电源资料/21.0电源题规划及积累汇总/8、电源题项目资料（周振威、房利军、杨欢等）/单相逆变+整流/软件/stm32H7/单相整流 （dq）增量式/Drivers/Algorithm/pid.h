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
#define VLOOP_KP 0.05f
#define VLOOP_KI 0.00001f // 增加可以减小过冲0.5-1.0，减小可以减少低频纹波
#define Vloop_UP 4.3f
#define Vloop_LOW -4.0f

#define ILOOP_KP 1.0f
#define ILOOP_KI 0.0f // 增加可以减小过冲0.5-1.0，减小可以减少低频纹波
#define Iloop_UP 50.0f
#define Iloop_LOW -50.0f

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


float pi_func(PI_CTRL_DATA_DEF *pi, float ref, float fbk);

extern PI_CTRL_DATA_DEF vloop_pi;
extern PI_CTRL_DATA_DEF iloop_pi;

typedef struct     //PID初始化参数，每次一个PID都要重新定义一个新名称。
{
  float  Kp;
  float  Ki;
	float  Kd;
	float Bias;           //偏差结果
	float Now_bias;       //保存本次偏差结果
	float Previous_bias;  //保存上次偏差结果 
	float Result;         //计算结果
	float Result_max;       //输出的最大值
	float Result_min;       //输出的最小值
	
	
} PID_TypeDef;

void PID_Init(void);
float Incremental_PID(PID_TypeDef *PID,float Measured,float Target);   //PID计算

extern    PID_TypeDef  PllLoop;


#endif // __PI_H__
