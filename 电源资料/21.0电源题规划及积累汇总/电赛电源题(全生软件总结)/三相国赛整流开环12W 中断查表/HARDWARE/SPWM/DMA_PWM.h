#ifndef __DMA_PWM_H
#define __DMA_PWM_H

#include "sys.h"

#define PI 3.1415926
#define SPWM_POINTS 400 // 定义SPWM波形点数
extern uint32_t spwm_data[SPWM_POINTS]; // 声明外部数组
extern uint32_t arr_spwm;

void DMA_Config(void);
void DMA_TIM_Init(void);
void NVIC_Config(void);
void DMA_PWM_Init(void);

#endif