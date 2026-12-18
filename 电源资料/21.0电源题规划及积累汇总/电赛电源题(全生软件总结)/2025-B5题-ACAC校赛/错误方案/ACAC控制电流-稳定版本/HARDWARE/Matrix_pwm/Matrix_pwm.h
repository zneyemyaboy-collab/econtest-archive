#ifndef _MATRIX_PWM_H
#define _MATRIX_PWM_H
#include "sys.h"

typedef enum {
    PWM1 = 1,  // TIM1_CH1
    PWM2,      // TIM1_CH2
    PWM3,      // TIM1_CH3
    PWM4,      // TIM8_CH1
    PWM5,      // TIM8_CH2
    PWM6,      // TIM8_CH3
    PWM7,      // TIM4_CH1+CH2
    PWM8,      // TIM4_CH3+CH4
    PWM9,      // TIM3_CH1+CH2
//    PWM10,     // TIM2_CH1+CH2
    PWM11,     // TIM5_CH1+CH2
    PWM12      // TIM5_CH3+CH4
} PWMxTYPEDEF;


void PWM_Out(uint16_t PWMx, float Duty, float Dead_Duty);
void Master_Cmd(FunctionalState Newstate);
/*新版本互补老版本的定时器*/
void TIM2_Master_Config(void) ;
void TIM8_Slave_Config(void)  ;
void TIM1_Slave_Config(void)  ;
void TIM4_Slave_Config(void) ;
void TIM5_Slave_Config(void) ;
void TIM3_Slave_Config(void) ;
#endif
