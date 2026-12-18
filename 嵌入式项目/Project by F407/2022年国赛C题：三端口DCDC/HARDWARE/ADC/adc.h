#ifndef __ADC_H
#define __ADC_H	

#include "sys.h" 
#include "delay.h"

void ADC123_Init(void);                // ADC通道初始化
void Adc_Init();
float ADC_Value(u8 Channel);

void ADC_IntToFloat(void);
float ADC_Value(u8 Channel);

#endif 







