#include "SPWM.h"
#include "SinCode.h"
#define SPWM_TABLE_SIZE 16411
uint16_t SPWM_Table[SPWM_TABLE_SIZE];

// 初始化SPWM表
//void SPWM_Table_Data(uint16_t cycle,uint16_t *SPWM_Table,float Um) 
//{
//    uint16_t i;
//    for (i = 0; i < cycle; i++) 
//	{
//        // 计算正弦值并映射到DAC输出范围（0 - 4095）
//        SPWM_Table[i] = (uint16_t)((Um*sin(( 1.0*i/(cycle-1))*2*3.1415926)+Um)*4095/3.3);
//    }
//}

// 定时器初始化
void TIM6_Init(uint32_t Wave_freq)
{
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;

    // 使能TIM6时钟
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM6, ENABLE);

    // 定时器6基本参数配置
    TIM_TimeBaseStructure.TIM_Period = Wave_freq;
    TIM_TimeBaseStructure.TIM_Prescaler = 0; // 预分频值
    TIM_TimeBaseStructure.TIM_ClockDivision = 0;
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit(TIM6, &TIM_TimeBaseStructure);

    // 配置定时器6触发输出（TRGO）
    TIM_SelectOutputTrigger(TIM6, TIM_TRGOSource_Update);

    // 使能定时器6
   
}

// DAC和DMA初始化
void DAC_DMA_Init(void) 
{
    GPIO_InitTypeDef GPIO_InitStructure;
    DAC_InitTypeDef DAC_InitStructure;
    DMA_InitTypeDef DMA_InitStructure;

    // 使能GPIOA、DAC和DMA1时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_DAC, ENABLE);
    RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA2, ENABLE);

    // 配置PA4为模拟输入输出
	
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;       //推挽输出模式
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;  
    GPIO_InitStructure.GPIO_Pin =  GPIO_Pin_4 ; 
    GPIO_SetBits(GPIOA,GPIO_Pin_4)  ;  
    GPIO_Init(GPIOA, &GPIO_InitStructure);      

    // DAC配置
    DAC_InitStructure.DAC_Trigger = DAC_Trigger_T6_TRGO;
    DAC_InitStructure.DAC_WaveGeneration = DAC_WaveGeneration_None;
    DAC_InitStructure.DAC_LFSRUnmask_TriangleAmplitude = DAC_LFSRUnmask_Bit0;
    DAC_InitStructure.DAC_OutputBuffer = DAC_OutputBuffer_Disable;
    DAC_Init(DAC_Channel_1, &DAC_InitStructure);

    // DMA配置
	DMA_StructInit( &DMA_InitStructure);        //DMA结构体初始化
    DMA_InitStructure.DMA_PeripheralBaseAddr = (uint32_t)&DAC->DHR12R1;
    DMA_InitStructure.DMA_MemoryBaseAddr = (uint32_t)SPWM_Table;
    DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralDST;
    DMA_InitStructure.DMA_BufferSize = SPWM_TABLE_SIZE;
    DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;
    DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;
    DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_HalfWord;
    DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_HalfWord;
    DMA_InitStructure.DMA_Mode = DMA_Mode_Circular;
    DMA_InitStructure.DMA_Priority = DMA_Priority_VeryHigh;
    DMA_InitStructure.DMA_M2M = DMA_M2M_Disable;
    DMA_Init(DMA2_Channel3, &DMA_InitStructure);

    // 使能DMA通道
    DMA_Cmd(DMA2_Channel3, ENABLE);
    // 使能DAC的DMA请求
    DAC_DMACmd(DAC_Channel_1, ENABLE);
    // 使能DAC通道
    DAC_Cmd(DAC_Channel_1, ENABLE);
}

void SinWave_Init(uint16_t Freq,float Um)
{
	uint32_t f1;
	f1=(u32)(72000000/sizeof(SPWM_Table)*2/Freq);//计算频率
//	SPWM_Table_Data(SPWM_TABLE_SIZE,SPWM_Table,Um);
	TIM6_Init(f1);
	DAC_DMA_Init();
	 TIM_Cmd(TIM6, ENABLE);
}