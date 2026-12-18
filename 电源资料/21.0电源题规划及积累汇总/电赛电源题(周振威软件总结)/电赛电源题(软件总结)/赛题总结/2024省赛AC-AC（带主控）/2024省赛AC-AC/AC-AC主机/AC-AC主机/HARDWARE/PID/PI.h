#ifndef __PI_H__
#define __PI_H__

#include "sys.h"
#include "arm_math.h"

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
} PID_TypeDef;



void PI_Init(PI_TypeDef *pid,float32_t Kp,float32_t Ki,float32_t max,float32_t min);
float32_t IncPIDCal(PI_TypeDef *pid, float32_t NowValue, float32_t AimValue);
void PI_clc(PI_TypeDef *pid);

void PID_clc(PID_TypeDef *pid);
float32_t PIDCal(PID_TypeDef *pid, float32_t NowValue, float32_t AimValue);
 void PID_Init(PID_TypeDef *pid,float32_t Kp,float32_t Ki,float Kd,float32_t max,float32_t min);

#endif 