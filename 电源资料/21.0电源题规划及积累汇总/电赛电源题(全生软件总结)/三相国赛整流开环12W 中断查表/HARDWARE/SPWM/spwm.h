#ifndef __SPWM_H
#define __SPWM_H
#include "sys.h"

void TIM1_SPWM_Init(u32 arr, u32 psc);
void CtrlPWM1Outputs(uint8_t mode);
void TIM8_SPWM_Init(u32 arr, u32 psc);
void CtrlPWM8Outputs(uint8_t mode);
void TIM3_Int_Init(u16 arr,u16 psc);

extern uint8_t PWM_flag1;
extern uint8_t PWM_flag2;

#endif

