#ifndef __ADC_H
#define __ADC_H

#include "sys.h"

#define ADC_SAMPLE_PNUM   1  //ADC采样点数
#define ADC_SAMPLE_CNUM   2  //ADC采样通道数

void adc_init(void);
uint32_t adc_get_result(uint32_t ch);

void MY_ADC_Init(void);
float Set_SamplingFre( float fs );

extern TIM_HandleTypeDef TIM3_Handler;

extern uint16_t AD_Value[ADC_SAMPLE_PNUM][ADC_SAMPLE_CNUM];
extern uint8_t ADC_Transfer_Flag; 

#endif 
