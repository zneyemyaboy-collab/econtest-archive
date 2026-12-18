#ifndef __SPWM_H
#define __SPWM_H

#include "stm32f10x.h"
#include "stdio.h"
#include "string.h"
#include "math.h"
#include "sys.h"
#include "stm32f10x_dac.h"
#include "stm32f10x_dma.h"
#include "stm32f10x_gpio.h"
#include "stm32f10x_tim.h"


void SPWM_Table_Data(uint16_t cycle,uint16_t *SPWM_Table,float Um) ;
void TIM6_Init(uint32_t Wave_freq);
void DAC_DMA_Init(void);
void SinWave_Init(uint16_t Freq,float Um);

#endif