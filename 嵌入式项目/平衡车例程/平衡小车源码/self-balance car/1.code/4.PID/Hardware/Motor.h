#ifndef __MOTOR_H
#define __MOTOR_H
#include "stdint.h"

void Motor_Init(void);
void LeftMotor_Speed(int16_t Speed);
void RightMotor_Speed(int16_t Speed);
void Motor_Limitation(int*LeftMotor,int*RightMotor);
#endif
