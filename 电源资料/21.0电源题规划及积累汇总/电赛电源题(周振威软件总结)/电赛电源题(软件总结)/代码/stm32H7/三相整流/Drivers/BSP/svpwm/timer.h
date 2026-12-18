#ifndef __TIMER_H
#define __TIMER_H

#include "sys.h"

void SVPWM_Init();
void SVPWM_DeadTime_Set(uint16_t ccr, uint8_t dtg);
void INT_TIM2_Config();
void svpwm_off();
void svpwm_on();
uint16_t TIM_GetCounter();	
void TIM4_Init(void);


#endif

