#ifndef _PWM_H
#define _PWM_H
#include "ti_msp_dl_config.h"

void PWM1_Out(float Duty);//PE9 PE8
void PWM2_Out(float Duty);//PE11 PE10
void PWM3_Out(float Duty);//PE13 PE12

void PWM4_Out(float Duty);//PC6 PA7
void PWM5_Out(float Duty);//PC7 PB0
void PWM6_Out(float Duty);//PC8 PB1

#endif
