#ifndef _TIMER_H
#define _TIMER_H
#include "sys.h"
#include "arm_math.h" 

extern double SinTab[400]; //储存生成的正弦波表

void SineWave_Data( u16 cycle ,double *D,float Um);
void TIM2_NVIC_Init(u32 arr,u32 psc);
void TIM3_NVIC_Init(u16 arr,u16 psc);
void TIM4_NVIC_Init(u16 arr,u16 psc);






#endif
