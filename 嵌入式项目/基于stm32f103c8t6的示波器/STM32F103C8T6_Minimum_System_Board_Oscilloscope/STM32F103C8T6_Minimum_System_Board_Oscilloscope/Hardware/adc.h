#ifndef __ADC_H
#define __ADC_H	
#include "sys.h"
//本程序只供学习使用，未经作者许可，不得用于其它任何用途
//ALIENTEK精英STM32开发板
//ADC 代码	   
//正点原子@ALIENTEK
//技术论坛:www.openedv.com
//修改日期:2012/9/7
//版本：V1.0
//版权所有，盗版必究。
//Copyright(C) 广州市星翼电子科技有限公司 2009-2019
//All rights reserved									  
////////////////////////////////////////////////////////////////////////////////// 
#define ADCDataLength 256
#define BaseVol 3.299f


extern uint16_t ADCData[ADCDataLength];


void MY_ADC_Init(void);

void MY_ADC_GPIO_Init(void);
void MY_ADC_Independent_Init(void);
void MY_ADC_DMA_Init(void);
void MY_ADC_DMA_NVIC_Init(void);
void MY_ADC_TIM3_Init(float fs); 

float Set_SamplingFre(float fs);


void MY_Get_Vol(float vol_data[ADCDataLength]);

 
#endif 
