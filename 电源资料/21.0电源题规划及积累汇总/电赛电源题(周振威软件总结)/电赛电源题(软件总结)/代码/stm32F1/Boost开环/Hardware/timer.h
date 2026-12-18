#ifndef __TIMER_H
#define __TIMER_H

#include "stm32f10x.h"                  // Device header

void TIME4_Init(u16 Period,u16 Prescaler);
void MOTOR_TIME3_Init(u16 Period,u16 Prescaler);
#endif