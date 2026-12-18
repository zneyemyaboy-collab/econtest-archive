#ifndef _PFC_H_
#define _PFC_H_
#include "sys.h"
#include "adc.h"
#include "math.h"
#include "arm_math.h"

typedef enum {
    SINGLE_PHASE,  // 单相
    THREE_PHASE    // 三相
} PFCType;

typedef struct {
    // 输入电压电流
    float Ua;
    float Ub;
    float Uc;
	  float Ia;
    float Ib;
    float Ic;
    
    // Clark变换结果
    float Ualpha;
    float Ubete;
    float Ialpha;
    float Ibete;
    // Park变换结果
    float Ud;
    float Uq;
	  float Id;
    float Iq;
    
    // PFC状态
    float theta;            // 当前角度（弧度）
    float sin_theta;        // sin(theta)
    float cos_theta;        // cos(theta)
    float prev_error;       // 上一次误差
    float prev_prev_error;  // 上上次误差
    
    // PID参数
    float Kp;
    float Ki;
    float Kd;
    float output_max;
    float output_min;
    
	float	Sinwt_Leading;//Sin(wt + 2/3*PI)
	float	Coswt_Leading;//Cos(wt + 2/3*PI)
	float	Sinwt_Lagging;//Sin(wt - 2/3*PI)
	float	Coswt_Lagging;//Cos(wt - 2/3*PI)

} PFC_State;

// 函数声明
void PFC_Init(PFC_State* PFC);
void PLL_Update(PFC_State* PFC, float Ua, float Ub, float Uc);
void ClarkTransform_U(PFC_State* PFC);
void ParkTransform_U(PFC_State* PFC);
void ClarkTransform_I(PFC_State* PFC);
void ParkTransform_I(PFC_State* PFC);
float SOGI_Filter(PFC_State* PFC, float input);
void dq_to_Uabc(PFC_State* PFC);
void Uabc_to_dq(PFC_State* PFC);  
void InvParkTransform(PFC_State* PFC) ;
#endif

