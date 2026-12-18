#ifndef _SPWM_H
#define _SPWM_H

#include "sys.h"

#define PI 3.1415926f

void INT_TIM2_Config(void);    
void Timer2_Start(void);
void TIM1_SPWM_Init(uint32_t arr, uint32_t psc);
void CtrlPWM1Outputs(uint8_t mode);
void TIM8_SPWM_Init(uint32_t arr, uint32_t psc);
void CtrlPWM8Outputs(uint8_t mode);
	
extern  uint8_t PWM_flag;
extern  uint8_t PWM_flag2;

#endif

