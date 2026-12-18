#include "pwm.h"
/**********************************************************************************************
//TIM8 PWM部分初始化 
//PWM输出初始化
//arr：自动重装值
//psc：时钟预分频数
//STM32F40_41xxx SystemCoreClock = 16800 0000
***********************************************************************************************/
void TIM8_PWM_Init(u32 arr,u32 psc)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	TIM_TimeBaseInitTypeDef  TIM_TimeBaseStructure;
	TIM_OCInitTypeDef  TIM_OCInitStructure;
	TIM_BDTRInitTypeDef TIM_BDTRInitStructure;
	NVIC_InitTypeDef NVIC_InitStructure;
	
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM8,ENABLE);  	//TIM1时钟使能
	
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC, ENABLE); //使能PORTC时钟
	GPIO_PinAFConfig(GPIOC,GPIO_PinSource6,GPIO_AF_TIM8); //GPIOC6复用为定时器8
	
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE); //使能PORTA时钟
	GPIO_PinAFConfig(GPIOA,GPIO_PinSource7,GPIO_AF_TIM8); //GPIOA7复用为定时器8
	
	// 输出比较通道 GPIO 初始化
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6;           //GPIOC6
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;        //复用功能
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;	//速度100MHz
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;      //推挽复用输出
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;        //上拉
	GPIO_Init(GPIOC,&GPIO_InitStructure);              	//初始化PC
	
	// 输出比较通道互补通道 GPIO 初始化
  GPIO_InitStructure.GPIO_Pin =  GPIO_Pin_7;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;      //推挽复用输出
  GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;        //上拉
  GPIO_Init(GPIOA, &GPIO_InitStructure);
	
	// 时基结构体初始化
	TIM_TimeBaseStructure.TIM_Prescaler= psc;  //定时器分频
	TIM_TimeBaseStructure.TIM_CounterMode=TIM_CounterMode_CenterAligned3; //中央对其
	TIM_TimeBaseStructure.TIM_Period=arr;   //自动重装载值
	TIM_TimeBaseStructure.TIM_ClockDivision=TIM_CKD_DIV1; 
	TIM_TimeBaseStructure.TIM_RepetitionCounter=0x01;// 重复计数器的值，没用到不用管
	TIM_TimeBaseInit(TIM8,&TIM_TimeBaseStructure);//初始化定时器8
	
	NVIC_InitStructure.NVIC_IRQChannel = TIM8_UP_TIM13_IRQn;   //TIM2中断TIM2_IRQn
  NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0x00;           //主优先级0级
  NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0x01;           //从优先级1级
  NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;      //IRQ通道被使能
  NVIC_Init(&NVIC_InitStructure);   
	
	TIM_ClearFlag(TIM8,TIM_IT_Update);   //必须先清除配置时候产生的更新标志
	TIM_ITConfig(TIM8,TIM_IT_Update,ENABLE );//使能指定的TIM1中断,允许更新中断（计数器溢出或软件初始化时）
	
	
	//初始化TIM8 Channel 互补PWM模式
	TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1; //选择定时器模式:TIM脉冲宽度调制模式2
 	TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;//比较输出使能
	TIM_OCInitStructure.TIM_OutputNState = TIM_OutputNState_Enable;// 互补输出使能
	TIM_OCInitStructure.TIM_Pulse = arr*0.5;// 设置占空比大小
	TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High;//输出极性:TIM输出比较极性低
	TIM_OCInitStructure.TIM_OCNPolarity = TIM_OCNPolarity_High;// 互补输出通道电平极性配置
	TIM_OCInitStructure.TIM_OCIdleState = TIM_OCIdleState_Set;// 输出通道空闲电平极性配置
	TIM_OCInitStructure.TIM_OCNIdleState = TIM_OCNIdleState_Reset;// 互补输出通道空闲电平极性配置
	TIM_OC1Init(TIM8, &TIM_OCInitStructure);  //根据T指定的参数初始化外设TIM1 OC1
	
	TIM_OC1PreloadConfig(TIM8, TIM_OCPreload_Enable);  //使能TIM1在CCR1上的预装载寄存器
	
	//刹车和死区结构体初始化，有关刹车和死区结构体的成员具体可参考BDTR寄存器的描述
  TIM_BDTRInitStructure.TIM_OSSRState = TIM_OSSRState_Enable;//TIM_OSSRState_Disable;
  TIM_BDTRInitStructure.TIM_OSSIState = TIM_OSSIState_Enable;//TIM_OSSRState_Disable;
  TIM_BDTRInitStructure.TIM_LOCKLevel = TIM_LOCKLevel_1;
	//输出比较信号死区时间配置，具体如何计算可参考 BDTR:UTG[7:0]的描述
	//这里配置的死区时间为152ns(11)   501ns(36)  751ns(54)  1002ns(72)  【13.9167ns / 1DeadTime     0.071856/ns】  //在F407，死区时间为原来的一半
  TIM_BDTRInitStructure.TIM_DeadTime = 15;
  TIM_BDTRInitStructure.TIM_Break = TIM_Break_Disable;
  //刹车禁用
	//当BKIN引脚检测到高电平的时候，输出比较信号被禁止，就好像是刹车一样
//  TIM_BDTRInitStructure.TIM_BreakPolarity = TIM_BreakPolarity_Low;
//  TIM_BDTRInitStructure.TIM_AutomaticOutput = TIM_AutomaticOutput_Disable;
  TIM_BDTRConfig(TIM8, &TIM_BDTRInitStructure);
	
  TIM_ARRPreloadConfig(TIM8,ENABLE);//ARPE使能
	
	TIM_Cmd(TIM8, ENABLE);  //使能TIM1
	
	// 主输出使能，当使用的是通用定时器时，这句不需要
	TIM_CtrlPWMOutputs(TIM8, ENABLE);
}  

