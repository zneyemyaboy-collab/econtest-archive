#ifndef __DAC_H
#define __DAC_H	 
#include "sys.h"
#include "delay.h"

// 定义波形相关参数
#define WAVE_LENGHT 64 // 一个周期的波形点数
#define DAC_DHR_12BITS  4096 // DAC分辨率
#define Basic_Vol 3.3

#define MAX_TIM_FRE WAVE_LENGHT * 40 * 1000
#define MIN_TIM_FRE WAVE_LENGHT

#define MAX_VOL 3.3
#define MIN_VOL 0

#define MAX_PHA 360
#define MIN_PHA 0
								    
void MY_DAC_Init(void);

void DAC1_TIM6_Configuration(uint32_t sample_rate);
void DAC2_TIM7_Configuration(uint32_t sample_rate);

float Set_DAC1_TIM6_Fre(float fs);
float Set_DAC2_TIM7_Fre(float fs);



void DAC1_ENABLE(void);
void DAC2_ENABLE(void);
void DAC1_DISABLE(void);
void DAC2_DISABLE(void);

void DAC1_Set(u32 choice);
void DAC2_Set(u32 choice);


void DAC1_DMA_Restart(void);
void DAC2_DMA_Restart(void);


float Judge_Fre(float fre); //判断频率是否正确
float Judge_Vol(float vol); //判断电压是否正确
float Judge_Pha(float pha); //判断相位是否正确



void Generate_SineWave(uint16_t *array, uint32_t size, float amplitude_ratio);
void Generate_TriangleWave(uint16_t *array, uint32_t size, float amplitude_ratio);
void Generate_SquareWave(uint16_t *array, uint32_t size, float amplitude_ratio);
void DAC_Out_Wave_Choice(u32 choice, u32 wave_choice,float vol);
void Set_Pha(u32 choice,u32 pha);

void Set_OUT1_Fre(float fs);
void Set_OUT2_Fre(float fs);

#endif

















