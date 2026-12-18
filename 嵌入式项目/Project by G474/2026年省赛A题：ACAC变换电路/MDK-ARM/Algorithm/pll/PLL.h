#ifndef _PLL_H
#define _PLL_H

#include "IIR.h"
#include "pid.h"
#include "main.h"
#include "arm_math.h"

#define FREQ 20000.f

extern float theta,w;
extern uint8_t PLL_Locked;

void PLL_Init(void);
void PLL_Calc(float input);

#endif

