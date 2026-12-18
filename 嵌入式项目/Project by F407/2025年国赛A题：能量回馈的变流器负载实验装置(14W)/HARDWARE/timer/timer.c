#include "timer.h"	


void TIM6_Configuration(void)
{
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    // 1. 使能TIM6时钟（TIM6挂载在APB1总线）
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM6, ENABLE);

    // 2. 配置定时器基础参数
    TIM_TimeBaseStructure.TIM_Prescaler = 1 - 1;       // 预分频值（假设系统时钟84MHz → 84MHz/8400 = 10KHz）
    TIM_TimeBaseStructure.TIM_Period = 4200 - 1;         // 
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up; // 向上计数（基本定时器默认模式）
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;     // 时钟分频因子（无分频）
    TIM_TimeBaseInit(TIM6, &TIM_TimeBaseStructure);

    // 3. 使能定时器更新中断
    TIM_ITConfig(TIM6, TIM_IT_Update, ENABLE);

    // 4. 配置NVIC
    NVIC_InitStructure.NVIC_IRQChannel = TIM6_DAC_IRQn;   // TIM6中断通道（与DAC共享）
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2; // 抢占优先级
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;    // 子优先级
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;       // 使能中断
    NVIC_Init(&NVIC_InitStructure);

    // 5. 启动定时器
    TIM_Cmd(TIM6, ENABLE);
}





