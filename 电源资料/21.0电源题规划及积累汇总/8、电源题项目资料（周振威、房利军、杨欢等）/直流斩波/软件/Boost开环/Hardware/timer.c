#include "timer.h"                  // Device header

//输出通道设置PWM占空比
// ************************************************************************************************* //
// ************************************************************************************************* //
//TIM4初始化设置 **此函数部分映射输出通道**
// Period   ：自动重装在值
// Prescaler：分频系数
void TIME4_Init(u16 Period, u16 Prescaler)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    TIM_OCInitTypeDef TIM_OCInitStructure;
    
    // 使能定时器4时钟
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM4, ENABLE);
    // 使能GPIO外设和AFIO复用功能模块时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    
    // GPIO配置
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6 | GPIO_Pin_7 | GPIO_Pin_8 | GPIO_Pin_9;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP; 
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    // 选择内部时钟
    TIM_InternalClockConfig(TIM4);
    
    // 初始化TIM4时基单元
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Down; // 选择计时器计数模式
    TIM_TimeBaseStructure.TIM_Period = Period; // 周期设置
    TIM_TimeBaseStructure.TIM_Prescaler = Prescaler; // 频率设置
    TIM_TimeBaseStructure.TIM_RepetitionCounter = 0;
    
    TIM_TimeBaseInit(TIM4, &TIM_TimeBaseStructure); // 初始化时基单元

    // 配置TIM4的PWM
    TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1;
    TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High;
    TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;

    // 根据Period调整TIM_Pulse的值以设置合适的占空比
    TIM_OCInitStructure.TIM_Pulse = Period / 2; // 50%占空比
    
    TIM_OC1Init(TIM4, &TIM_OCInitStructure);
    TIM_OC2Init(TIM4, &TIM_OCInitStructure);
    TIM_OC3Init(TIM4, &TIM_OCInitStructure);
    TIM_OC4Init(TIM4, &TIM_OCInitStructure);

    // 启动TIM4
    TIM_Cmd(TIM4, ENABLE);
}

//输出通道设置PWM占空比
// ************************************************************************************************* //
// ************************************************************************************************* //
//TIM3初始化设置 **此函数部分映射输出通道**
// Period   ：自动重装在值
// Prescaler：分频系数
//CH1\CH2 ->> PB4\PB5;
//CH3\CH4 ->> PB0\PB1;
void MOTOR_TIME3_Init(u16 Period,u16 Prescaler) //此处设置为 *(999,71)*
{
	GPIO_InitTypeDef  GPIO_Inittim3;
	TIM_TimeBaseInitTypeDef  TIM_TimeBaseInittim3;
	TIM_OCInitTypeDef  TIM_OCInittim3;
	
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO,ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB,ENABLE);  //使能GPIOB时钟
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3,ENABLE);  //定时器3时钟
	GPIO_PinRemapConfig(GPIO_PartialRemap_TIM3,ENABLE);   //TIM3部分冲映射
	GPIO_PinRemapConfig(GPIO_Remap_SWJ_JTAGDisable,ENABLE); //关闭JTAG-DP
	
	
	TIM_DeInit(TIM3);
	GPIO_Inittim3.GPIO_Pin = GPIO_Pin_4 | GPIO_Pin_5 | GPIO_Pin_0 | GPIO_Pin_1;
	GPIO_Inittim3.GPIO_Mode = GPIO_Mode_AF_PP;  //复用推挽输出
	GPIO_Inittim3.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOB,&GPIO_Inittim3);//初始化GPIO
	
	TIM_TimeBaseInittim3.TIM_ClockDivision=TIM_CKD_DIV1; //时钟分割
	TIM_TimeBaseInittim3.TIM_CounterMode=TIM_CounterMode_Up;  //向上计数模式
	TIM_TimeBaseInittim3.TIM_Period=Period;   //自动重装载值
	TIM_TimeBaseInittim3.TIM_Prescaler=Prescaler;   //预分频值
	TIM_TimeBaseInit(TIM3,&TIM_TimeBaseInittim3);
	
	TIM_OCInittim3.TIM_OCMode=TIM_OCMode_PWM2;  //选择我PWM2模式输出
	TIM_OCInittim3.TIM_OCPolarity=TIM_OCPolarity_High;  //高电平有效
	TIM_OCInittim3.TIM_Pulse = 3600;         //设置初始比较值为0
	TIM_OCInittim3.TIM_OutputState=TIM_OutputState_Enable; //使能输出状态
	TIM_OC1Init(TIM3,&TIM_OCInittim3);   //初始化以上参数
	TIM_OC1PreloadConfig(TIM3,TIM_OCPreload_Enable);  //使能输出比较
	
	TIM_OCInittim3.TIM_OCMode=TIM_OCMode_PWM2;  //选择我PWM2模式输出
	TIM_OCInittim3.TIM_OCPolarity=TIM_OCPolarity_High;  //高电平有效
	TIM_OCInittim3.TIM_Pulse = 3600;         //设置初始比较值为0
	TIM_OCInittim3.TIM_OutputState=TIM_OutputState_Enable; //使能输出状态
	TIM_OC2Init(TIM3,&TIM_OCInittim3);   //初始化以上参数
	TIM_OC2PreloadConfig(TIM3,TIM_OCPreload_Enable);  //使能输出比较
	
	TIM_OCInittim3.TIM_OCMode=TIM_OCMode_PWM2;
	TIM_OCInittim3.TIM_OCPolarity=TIM_OCPolarity_High;
	TIM_OCInittim3.TIM_Pulse = 3600;
	TIM_OCInittim3.TIM_OutputState=TIM_OutputState_Enable;
	TIM_OC3Init(TIM3,&TIM_OCInittim3);
	TIM_OC3PreloadConfig(TIM3,TIM_OCPreload_Enable);
	
	TIM_OCInittim3.TIM_OCMode=TIM_OCMode_PWM2;
	TIM_OCInittim3.TIM_OCPolarity=TIM_OCPolarity_High;
	TIM_OCInittim3.TIM_Pulse = 3600;
	TIM_OCInittim3.TIM_OutputState=TIM_OutputState_Enable;
	TIM_OC4Init(TIM3,&TIM_OCInittim3);
	TIM_OC4PreloadConfig(TIM3,TIM_OCPreload_Enable);
	
	TIM_ARRPreloadConfig(TIM3,ENABLE);
	TIM_Cmd(TIM3,ENABLE);
}
