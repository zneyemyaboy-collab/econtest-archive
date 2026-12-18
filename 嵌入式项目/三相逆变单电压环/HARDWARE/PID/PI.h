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




void PI_Init(PI_TypeDef *pid,float32_t Kp,float32_t Ki,float32_t max,float32_t min);
float32_t IncPIDCal(PI_TypeDef *pid, float32_t NowValue, float32_t AimValue);
void PI_clc(PI_TypeDef *pid);

#endif 