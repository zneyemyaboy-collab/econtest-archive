#ifndef __DMA_PWM_H
#define __DMA_PWM_H

#include "sys.h"

#define PI 3.1415926

extern u16 arr;

void DMA_Config(void);
void DMA_TIM_Init(void);
void NVIC_Config(void);
void DMA_PWM_Init(void);

#endif