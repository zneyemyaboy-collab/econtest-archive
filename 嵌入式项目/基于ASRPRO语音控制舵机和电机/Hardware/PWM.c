#include "stm32f10x.h"                  // Device header



void PWM_Init(void)
{
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3,ENABLE);//定时器3用于驱动舵机
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
	
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_7|GPIO_Pin_6;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);
	
	TIM_InternalClockConfig(TIM3);
	
	//配置TIM3的时基单元
	TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure;
	TIM_TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1;
	TIM_TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;
	TIM_TimeBaseInitStructure.TIM_Period = 20000 - 1;		//ARR
	TIM_TimeBaseInitStructure.TIM_Prescaler = 72 - 1;		//PSC
	TIM_TimeBaseInitStructure.TIM_RepetitionCounter = 0;
	TIM_TimeBaseInit(TIM3, &TIM_TimeBaseInitStructure);
	
	//将TIM3配置为输出比较模式
	TIM_OCInitTypeDef TIM_OCInitStructure;
	TIM_OCStructInit(&TIM_OCInitStructure);
	TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1;
	TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High;
	TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;
	TIM_OCInitStructure.TIM_Pulse = 0;		//CCR
	TIM_OC2Init(TIM3, &TIM_OCInitStructure);//通道2使能
	TIM_OC1Init(TIM3, &TIM_OCInitStructure);//通道1使能

	TIM_Cmd(TIM3, ENABLE);//定时器3使能
}

void PWM_Capture_ASRPRO_Init(void)
{
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2,ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM1,ENABLE);
	RCC_APB2PeriphClockCmd( RCC_APB2Periph_GPIOA,ENABLE);
	
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_8|GPIO_Pin_0;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);

	TIM_InternalClockConfig(TIM1);
	TIM_InternalClockConfig(TIM2);
	
	//配置TIM1的时基单元
	TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure;
	TIM_TimeBaseInitStructure.TIM_ClockDivision=0;
	TIM_TimeBaseInitStructure.TIM_CounterMode=TIM_CounterMode_Up;
	TIM_TimeBaseInitStructure.TIM_Period=65536 - 1;
	TIM_TimeBaseInitStructure.TIM_Prescaler=72 - 1;
	TIM_TimeBaseInitStructure.TIM_RepetitionCounter=0;
	TIM_TimeBaseInit(TIM1,&TIM_TimeBaseInitStructure);
	
	//配置TIM2的时基单元
	TIM_TimeBaseInit(TIM2,&TIM_TimeBaseInitStructure);
	
	//配置TIM1的输入捕获模式
	TIM_ICInitTypeDef TIM_ICInitStructure;
	TIM_ICInitStructure.TIM_Channel=TIM_Channel_1;
	TIM_ICInitStructure.TIM_ICPolarity=TIM_ICPolarity_Rising;//捕获上升沿
	TIM_ICInitStructure.TIM_ICSelection=TIM_ICSelection_DirectTI;//直接模式
	TIM_ICInitStructure.TIM_ICPrescaler=0;
	TIM_ICInitStructure.TIM_ICFilter=0xF;
	TIM_ICInit(TIM1,&TIM_ICInitStructure);//打通定时器1的通道1
	
	TIM_ICInitStructure.TIM_Channel=TIM_Channel_2;
	TIM_ICInitStructure.TIM_ICPolarity=TIM_ICPolarity_Falling;//捕获下降沿
	TIM_ICInitStructure.TIM_ICSelection=TIM_ICSelection_IndirectTI;//交叉模式
	TIM_ICInitStructure.TIM_ICPrescaler=0;
	TIM_ICInitStructure.TIM_ICFilter=0xF;
	TIM_ICInit(TIM1,&TIM_ICInitStructure);//打通定时器1的通道2

	//配置TIM2的输入捕获模式
	TIM_ICInitStructure.TIM_Channel=TIM_Channel_1;
	TIM_ICInitStructure.TIM_ICPolarity=TIM_ICPolarity_Rising;//捕获上升沿
	TIM_ICInitStructure.TIM_ICSelection=TIM_ICSelection_DirectTI;//直接模式
	TIM_ICInitStructure.TIM_ICPrescaler=0;
	TIM_ICInitStructure.TIM_ICFilter=0xF;
	TIM_ICInit(TIM2,&TIM_ICInitStructure);//打通定时器2的通道1
	
	TIM_ICInitStructure.TIM_Channel=TIM_Channel_2;
	TIM_ICInitStructure.TIM_ICPolarity=TIM_ICPolarity_Falling;//捕获下降沿
	TIM_ICInitStructure.TIM_ICSelection=TIM_ICSelection_IndirectTI;//交叉模式
	TIM_ICInitStructure.TIM_ICPrescaler=0;
	TIM_ICInitStructure.TIM_ICFilter=0xF;
	TIM_ICInit(TIM2,&TIM_ICInitStructure);//打通定时器2的通道2

	TIM_SelectInputTrigger(TIM1,TIM_TS_TI1FP1);
	TIM_SelectSlaveMode(TIM1,TIM_SlaveMode_Reset);
	
	TIM_SelectInputTrigger(TIM2,TIM_TS_TI1FP1);
	TIM_SelectSlaveMode(TIM2,TIM_SlaveMode_Reset);

	//启动定时器1和定时器2的输入捕获
	TIM_Cmd(TIM1,ENABLE);
	TIM_Cmd(TIM2,ENABLE);

}

void PWM_SetCompare2(uint16_t Compare)//定时器3的通道2
	
{
	TIM_SetCompare2(TIM3, Compare);
}

void PWM_SetCompare1(uint16_t Compare)//定时器3的通道1
	
{
	TIM_SetCompare1(TIM3, Compare);
}

uint16_t PWM_GetFreq(void)
{
	return (1000000 /( TIM_GetCapture1(TIM1) + 1))+1;
}

uint32_t PWM_GetDuty(void)
{
	return (TIM_GetCapture2(TIM1)+1)*100/(TIM_GetCapture1(TIM1)+1);
}

uint16_t PWM_GetFreq_2(void)
{
	return (1000000 /( TIM_GetCapture1(TIM2) + 1))+1;
}

uint32_t PWM_GetDuty_2(void)
{
	return (TIM_GetCapture2(TIM2)+1)*100/(TIM_GetCapture1(TIM2)+1);
}





