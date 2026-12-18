#ifndef __TIMER_H
#define __TIMER_H

//void TIM4_Int_Init(u16 arr,u16 psc);
//void TIM3_Int_Init(u16 arr,u16 psc);
void TIM2_PWM_Init(u16 arr,u16 psc,u16 x);

void TIM1_Init();
uint8_t IC_GetDuty(void);
#endif
