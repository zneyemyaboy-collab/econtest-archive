#include "DMA_PWM.h"
#include "math.h"

// 定义SPWM波形的点数和波形数据
#define SPWM_POINTS 400
uint32_t spwm_data[SPWM_POINTS]; // 声明外部数组
uint32_t arr_spwm=4200;
float Am=0.8;

void DMA_TIM_Init()
{
    GPIO_InitTypeDef GPIO_InitStructure;
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    TIM_OCInitTypeDef TIM_OCStruct;
    TIM_BDTRInitTypeDef TIM_BDTRStruct;

    // 使能定时器1和GPIO时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM1, ENABLE);
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOE, ENABLE);

    // 将GPIO引脚复用为定时器功能
    GPIO_PinAFConfig(GPIOE, GPIO_PinSource8, GPIO_AF_TIM1);
    GPIO_PinAFConfig(GPIOE, GPIO_PinSource9, GPIO_AF_TIM1);
    GPIO_PinAFConfig(GPIOE, GPIO_PinSource10, GPIO_AF_TIM1);
    GPIO_PinAFConfig(GPIOE, GPIO_PinSource11, GPIO_AF_TIM1);

    // 配置GPIO引脚
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_8 | GPIO_Pin_9 | GPIO_Pin_10 | GPIO_Pin_11;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_DOWN;
    GPIO_Init(GPIOE, &GPIO_InitStructure);
    
    // 定时器基本配置
    TIM_DeInit(TIM1);
    TIM_TimeBaseStructure.TIM_Prescaler = 1-1;      //定时器分频
    TIM_TimeBaseStructure.TIM_Period = arr_spwm - 1;         //自动重装载值
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up; //向上计数模式
    TIM_TimeBaseInit(TIM1, &TIM_TimeBaseStructure);
    // 在 TIM_TimeBaseInit 后添加以下代码
		TIM_UpdateRequestConfig(TIM1, TIM_UpdateSource_Regular); // 确保仅计数器溢出时触发更新事件
    // PWM通道配置
    TIM_OCStruct.TIM_OCMode = TIM_OCMode_PWM1;
    TIM_OCStruct.TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCStruct.TIM_OutputNState = TIM_OutputNState_Enable;
    TIM_OCStruct.TIM_OCPolarity = TIM_OCPolarity_High;     //互补输出比较极性高
    TIM_OCStruct.TIM_OCNPolarity = TIM_OCPolarity_High;    //输出比较极性高
    TIM_OCStruct.TIM_OCIdleState = TIM_OCIdleState_Reset;  //当MOE=0重置输出比较空闲状态
    TIM_OCStruct.TIM_OCNIdleState = TIM_OCNIdleState_Reset;
    TIM_OCStruct.TIM_Pulse = arr_spwm/2;     /*占空比*/
    TIM_OCStruct.TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCStruct.TIM_OutputNState = TIM_OutputNState_Enable;
    TIM_OC1Init(TIM1, &TIM_OCStruct);
    TIM_OC2Init(TIM1, &TIM_OCStruct);
    TIM_OC1PreloadConfig(TIM1, TIM_OCPreload_Enable); // 预装载
    TIM_OC2PreloadConfig(TIM1, TIM_OCPreload_Enable);

    /*自动输出使能，断开，死区时间和锁定配置
     *死区时间计算请参见参考手册*/
    TIM_BDTRStruct.TIM_OSSRState = TIM_OSSRState_Enable;
    TIM_BDTRStruct.TIM_OSSIState = TIM_OSSIState_Enable;
    TIM_BDTRStruct.TIM_LOCKLevel = TIM_LOCKLevel_1;
    TIM_BDTRStruct.TIM_DeadTime = 0x50;
    TIM_BDTRStruct.TIM_Break = TIM_Break_Disable;
    TIM_BDTRStruct.TIM_BreakPolarity = TIM_BreakPolarity_High;
    TIM_BDTRStruct.TIM_AutomaticOutput = TIM_AutomaticOutput_Disable;
    TIM_BDTRConfig(TIM1, &TIM_BDTRStruct);

    // 使能定时器1
    TIM_Cmd(TIM1, ENABLE);
    
		TIM_OC1PreloadConfig(TIM1, TIM_OCPreload_Enable);//预装载
		TIM_OC2PreloadConfig(TIM1, TIM_OCPreload_Enable);
		TIM_CtrlPWMOutputs(TIM1, ENABLE);
		
    // 使能定时器1更新DMA请求
    TIM_DMACmd(TIM1, TIM_DMA_Update, ENABLE);
}

void DMA_Config(void)
{
    DMA_InitTypeDef DMA_InitStructure;

    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA2, ENABLE); // 使能DMA2时钟

    DMA_DeInit(DMA2_Stream5);
	/* 选择DMA通道6（TIM1_UP事件对应DMA2 Stream5通道6，参见STM32手册映射表）*/
    DMA_InitStructure.DMA_Channel = DMA_Channel_6;
    DMA_InitStructure.DMA_PeripheralBaseAddr = (uint32_t)&TIM1->CCR1;//当外设
    DMA_InitStructure.DMA_Memory0BaseAddr = (uint32_t)spwm_data;//当内存
    DMA_InitStructure.DMA_DIR = DMA_DIR_MemoryToPeripheral;
    DMA_InitStructure.DMA_BufferSize = SPWM_POINTS;
    DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;//外设不递增
    DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;//内存递增
    DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Word;//外设大小32位
    DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_Word;//内存大小32位
    DMA_InitStructure.DMA_Mode = DMA_Mode_Circular;//循环
    DMA_InitStructure.DMA_Priority = DMA_Priority_High;
    DMA_InitStructure.DMA_FIFOMode = DMA_FIFOMode_Disable;
    DMA_InitStructure.DMA_FIFOThreshold = DMA_FIFOThreshold_HalfFull;
    DMA_InitStructure.DMA_MemoryBurst = DMA_MemoryBurst_Single;
    DMA_InitStructure.DMA_PeripheralBurst = DMA_PeripheralBurst_Single;
    DMA_Init(DMA2_Stream5, &DMA_InitStructure);

    DMA_Cmd(DMA2_Stream5, ENABLE); // 使能DMA传输
}

//void NVIC_Config(void)
//{
//    NVIC_InitTypeDef NVIC_InitStructure;

//    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);

//    NVIC_InitStructure.NVIC_IRQChannel = DMA2_Stream5_IRQn;
//    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
//    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
//    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
//    NVIC_Init(&NVIC_InitStructure);

//    // 使能DMA传输完成中断
//    DMA_ITConfig(DMA2_Stream5, DMA_IT_TC, ENABLE);
//}

// DMA传输完成中断处理函数
// 2M的中断配置
void DMA2_Stream5_IRQHandler(void)
{
    if (DMA_GetITStatus(DMA2_Stream5, DMA_IT_TCIF5))
    {
        DMA_ClearITPendingBit(DMA2_Stream5, DMA_IT_TCIF5);
    }
}

void DMA_PWM_Init(void)
{
		DMA_TIM_Init(); 
		DMA_Config();
//	  NVIC_Config();
	  // 初始化SPWM波形数据
    for (uint16_t i = 0; i < SPWM_POINTS; i++)
    {
        spwm_data[i] = (uint32_t)((arr_spwm/2 + arr_spwm/2  * sinf(2 * PI * i / SPWM_POINTS))*Am); // 生成正弦波数据
    }
}
