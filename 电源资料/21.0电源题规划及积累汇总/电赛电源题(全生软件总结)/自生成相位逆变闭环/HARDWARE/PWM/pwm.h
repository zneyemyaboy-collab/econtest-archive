#ifndef _PWM_H
#define _PWM_H
#include "sys.h"


void TIM1_PWM_Init(u32 arr,u32 psc);
void PWM1_Out(float Duty);//PE9 PE8
void PWM2_Out(float Duty);//PE11 PE10
void PWM3_Out(float Duty);//PE13 PE12

void TIM8_PWM_Init(u32 arr,u32 psc);
void PWM4_Out(float Duty);//PC6 PA7
void PWM5_Out(float Duty);//PC7 PB0
void PWM6_Out(float Duty);//PC8 PB1

void PWM1_2_Out(float Duty1,float Duty2);

/*通用定时器的PWM1 PWM2模式相反互补，死区改变占空比*/
void TIM4_PWM_Init(u32 arr,u32 psc);
void PWM7_Out(float Duty,float Dead_Duty);//PD12 PD13
void PWM8_Out(float Duty,float Dead_Duty);//PD14 PD15

void TIM3_PWM_Init(u32 arr,u32 psc);
void PWM9_Out(float Duty,float Dead_Duty);//PB4 PB5


void TIM2_PWM_Init(u32 arr,u32 psc);
void PWM10_Out(float Duty,float Dead_Duty);//PA15 PB3

void TIM5_PWM_Init(u32 arr,u32 psc);
void PWM11_Out(float Duty,float Dead_Duty);//PA0 PA1
void PWM12_Out(float Duty,float Dead_Duty);//PA2 PA3

void TIM9_PWM_Init(u32 arr, u32 psc);

#endif
