#ifndef _ADC_H_
#define _ADC_H_

#include "sys.h"

void Adc_Init(void);  //ADC通道初始化
uint16_t Read_ADC(uint8_t channel);
float Get_Voltage(uint8_t channel);

#endif