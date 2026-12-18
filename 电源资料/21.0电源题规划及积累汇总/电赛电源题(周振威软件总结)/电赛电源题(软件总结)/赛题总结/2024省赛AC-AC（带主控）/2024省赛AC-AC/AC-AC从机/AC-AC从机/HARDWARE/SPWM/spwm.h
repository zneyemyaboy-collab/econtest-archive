#ifndef __SPWM_H
#define __SPWM_H
#include "sys.h"

void TIM1_SPWM_Init(u32 arr, u32 psc);
void TIM3_Int_Init(u16 arr,u16 psc);
void CtrlPWM1Outputs(uint8_t mode);

extern uint8_t PWM_flag;

#endif

