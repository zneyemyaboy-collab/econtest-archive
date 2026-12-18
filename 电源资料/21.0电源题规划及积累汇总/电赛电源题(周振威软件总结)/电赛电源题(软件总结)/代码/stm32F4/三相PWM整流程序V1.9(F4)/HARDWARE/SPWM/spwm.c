#include "spwm.h"

/******************************************************************************************* 
//TIM1 SPWM部分初始化
//PWM输出初始化
//arr：自动重装值
//psc：时钟预分频数
********************************************************************************************/

void TIM1_PWM_Init(u32 arr, u32 psc)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	TIM_TimeBaseInitTypeDef  TIM_TimeBaseStructure;
	TIM_OCInitTypeDef  TIM_OCInitStructure;
	TIM_BDTRInitTypeDef TIM_BDTRInitStructure;
	NVIC_InitTypeDef NVIC_InitStructure;

	RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM1, ENABLE);   //TIM1时钟使能
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOE, ENABLE);

	GPIO_PinAFConfig(GPIOE, GPIO_PinSource9, GPIO_AF_TIM1);
	//GPIO_PinAFConfig(GPIOE, GPIO_PinSource8, GPIO_AF_TIM1);
	GPIO_PinAFConfig(GPIOE, GPIO_PinSource11, GPIO_AF_TIM1);
	//GPIO_PinAFConfig(GPIOE, GPIO_PinSource10, GPIO_AF_TIM1);
	GPIO_PinAFConfig(GPIOE, GPIO_PinSource13, GPIO_AF_TIM1);
	//GPIO_PinAFConfig(GPIOE, GPIO_PinSource12, GPIO_AF_TIM1);

//	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_8 | GPIO_Pin_9 | GPIO_Pin_10 | GPIO_Pin_11 | GPIO_Pin_12 | GPIO_Pin_13;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9 | GPIO_Pin_11 | GPIO_Pin_13;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;        //复用功能
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;	//速度100MHz
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;      //推挽复用输出
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;        //上拉
	GPIO_Init(GPIOE, &GPIO_InitStructure);               //初始化PE

	// 时基结构体初始化
	TIM_TimeBaseStructure.TIM_Prescaler = psc;//定时器分频1->0分
	TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_CenterAligned3; //中央对其
	TIM_TimeBaseStructure.TIM_Period = arr;//自动重装载值
	TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
	TIM_TimeBaseStructure.TIM_RepetitionCounter = 0x01;//重复计数器的值，没用到不用管
	TIM_TimeBaseInit(TIM1, &TIM_TimeBaseStructure);//初始化定时器1

	NVIC_InitStructure.NVIC_IRQChannel = TIM1_UP_TIM10_IRQn;;   //TIM2中断TIM2_IRQn
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0x00;           //主优先级0级
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0x00;           //从优先级0级
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;      //IRQ通道被使能
	NVIC_Init(&NVIC_InitStructure);

	TIM_ClearFlag(TIM1, TIM_IT_Update);   //必须先清除配置时候产生的更新标志
	TIM_ITConfig(TIM1, TIM_IT_Update, ENABLE);//使能指定的TIM1中断,允许更新中断（计数器溢出或软件初始化时）

	//初始化TIM1 Channel 互补PWM模式
	TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM2;//选择定时器模式:TIM脉冲宽度调制模式2
	TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;//比较输出使能
	TIM_OCInitStructure.TIM_OutputNState = TIM_OutputNState_Enable;//互补输出使能
	TIM_OCInitStructure.TIM_Pulse = arr / 5;//设置占空比大小
	TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High;//输出极性:TIM输出比较极性低
	TIM_OCInitStructure.TIM_OCNPolarity = TIM_OCNPolarity_High;//互补输出通道电平极性配置
	TIM_OCInitStructure.TIM_OCIdleState = TIM_OCIdleState_Set;//输出通道空闲电平极性配置
	TIM_OCInitStructure.TIM_OCNIdleState = TIM_OCNIdleState_Reset;//互补输出通道空闲电平极性配置
	TIM_OC1Init(TIM1, &TIM_OCInitStructure);//根据T指定的参数初始化外设TIM1 OC1
	TIM_OC2Init(TIM1, &TIM_OCInitStructure);
	TIM_OC3Init(TIM1, &TIM_OCInitStructure);

	TIM_OC1PreloadConfig(TIM1, TIM_OCPreload_Enable);//使能TIM1在CCR1上的预装载寄存器
	TIM_OC2PreloadConfig(TIM1, TIM_OCPreload_Enable);//使能TIM1在CCR1上的预装载寄存器
	TIM_OC3PreloadConfig(TIM1, TIM_OCPreload_Enable);//使能TIM1在CCR1上的预装载寄存器

  //刹车和死区结构体初始化，有关刹车和死区结构体的成员具体可参考BDTR寄存器的描述
	TIM_BDTRInitStructure.TIM_OSSRState = TIM_OSSRState_Enable;//TIM_OSSRState_Disable;
	TIM_BDTRInitStructure.TIM_OSSIState = TIM_OSSIState_Enable;//TIM_OSSRState_Disable;
	TIM_BDTRInitStructure.TIM_LOCKLevel = TIM_LOCKLevel_1;
	//输出比较信号死区时间配置，具体如何计算可参考 BDTR:UTG[7:0]的描述
	// 这里配置的死区时间为152ns(11)   501ns(36)  751ns(54)  1002ns(72)  【13.9167ns / 1DeadTime     0.071856/ns】  //在F407，死区时间为原来的一半
	TIM_BDTRInitStructure.TIM_DeadTime = 20;
	TIM_BDTRInitStructure.TIM_Break = TIM_Break_Disable;
	//刹车禁用
	// 当BKIN引脚检测到高电平的时候，输出比较信号被禁止，就好像是刹车一样
  //  TIM_BDTRInitStructure.TIM_BreakPolarity = TIM_BreakPolarity_Low;
  //  TIM_BDTRInitStructure.TIM_AutomaticOutput = TIM_AutomaticOutput_Disable;
	TIM_BDTRConfig(TIM1, &TIM_BDTRInitStructure);

	TIM_ARRPreloadConfig(TIM1, ENABLE);//ARPE使能

	TIM_Cmd(TIM1, ENABLE);  //使能TIM1

	// 主输出使能，当使用的是通用定时器时，这句不需要
	TIM_CtrlPWMOutputs(TIM1, ENABLE);
}



	


