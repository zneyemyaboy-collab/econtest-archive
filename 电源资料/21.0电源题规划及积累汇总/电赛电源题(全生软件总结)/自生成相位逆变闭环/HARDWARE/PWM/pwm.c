#include "led.h"
#include "usart.h"
#include "pwm.h"
/**********************************************************************************************
//TIM1 PWM部分初始化 
//PWM输出初始化
//arr：自动重装值
//psc：时钟预分频数
//中央对齐则频率减半
TIMClock = 8400 0000
//硬件对应PWM123
***********************************************************************************************/
void TIM1_PWM_Init(u32 arr,u32 psc)
{
    GPIO_InitTypeDef GPIO_InitStruct;
    TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStruct;
    TIM_OCInitTypeDef TIM_OCInitStruct;
    TIM_BDTRInitTypeDef TIM_BDTRInitStruct;

    // 1. 开启时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM1, ENABLE);
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOE, ENABLE);

    // 2. 配置GPIO（TIM1通道1-3对应PE8-PE13）
    // CH1: PE9 (PWM1), CH1N: PE8
    // CH2: PE11 (PWM2), CH2N: PE10
    // CH3: PE13 (PWM3), CH3N: PE12
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_8 | GPIO_Pin_9 | GPIO_Pin_10 | 
                              GPIO_Pin_11 | GPIO_Pin_12 | GPIO_Pin_13;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_100MHz;
    GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_DOWN;
    GPIO_Init(GPIOE, &GPIO_InitStruct);
		
    // 设置复用功能映射  
    GPIO_PinAFConfig(GPIOE, GPIO_PinSource8, GPIO_AF_TIM1);  // CH1N
    GPIO_PinAFConfig(GPIOE, GPIO_PinSource9, GPIO_AF_TIM1);  // CH1
    GPIO_PinAFConfig(GPIOE, GPIO_PinSource10, GPIO_AF_TIM1); // CH2N
    GPIO_PinAFConfig(GPIOE, GPIO_PinSource11, GPIO_AF_TIM1); // CH2
    GPIO_PinAFConfig(GPIOE, GPIO_PinSource12, GPIO_AF_TIM1); // CH3N
    GPIO_PinAFConfig(GPIOE, GPIO_PinSource13, GPIO_AF_TIM1); // CH3

    // 3. 定时器时基配置
    TIM_TimeBaseInitStruct.TIM_Prescaler = psc;
    TIM_TimeBaseInitStruct.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInitStruct.TIM_Period = arr;
    TIM_TimeBaseInitStruct.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseInitStruct.TIM_RepetitionCounter = 0;
    TIM_TimeBaseInit(TIM1, &TIM_TimeBaseInitStruct);
   

		// 4. 输出比较配置（三通道PWM1模式）
    TIM_OCInitStruct.TIM_OCMode = TIM_OCMode_PWM1;
    TIM_OCInitStruct.TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCInitStruct.TIM_OutputNState = TIM_OutputNState_Enable;
    TIM_OCInitStruct.TIM_OCPolarity = TIM_OCPolarity_High;
    TIM_OCInitStruct.TIM_OCNPolarity = TIM_OCNPolarity_High;
    TIM_OCInitStruct.TIM_OCIdleState = TIM_OCIdleState_Reset;
    TIM_OCInitStruct.TIM_OCNIdleState = TIM_OCNIdleState_Reset;

    // 通道1配置
    TIM_OCInitStruct.TIM_Pulse = arr * 0.5; // 默认50%占空比
    TIM_OC1Init(TIM1, &TIM_OCInitStruct);
    TIM_OC1PreloadConfig(TIM1, TIM_OCPreload_Enable);

    // 通道2配置
    TIM_OCInitStruct.TIM_Pulse = arr * 0.4; // 默认40%占空比
    TIM_OC2Init(TIM1, &TIM_OCInitStruct);
    TIM_OC2PreloadConfig(TIM1, TIM_OCPreload_Enable);

    // 通道3配置
    TIM_OCInitStruct.TIM_Pulse = arr * 0.5; // 默认0%占空比
    TIM_OC3Init(TIM1, &TIM_OCInitStruct);
    TIM_OC3PreloadConfig(TIM1, TIM_OCPreload_Enable);

    // 5. 死区时间配置（单位：ns）
    TIM_BDTRInitStruct.TIM_OSSRState = TIM_OSSRState_Enable;
    TIM_BDTRInitStruct.TIM_OSSIState = TIM_OSSIState_Enable;
    TIM_BDTRInitStruct.TIM_LOCKLevel = TIM_LOCKLevel_1;
    TIM_BDTRInitStruct.TIM_DeadTime = 15;  // 约152ns @168MHz
    TIM_BDTRInitStruct.TIM_Break = TIM_Break_Disable;
    TIM_BDTRConfig(TIM1, &TIM_BDTRInitStruct);

			TIM_OC1PreloadConfig(TIM1, TIM_OCPreload_Enable);//预装载
			TIM_OC2PreloadConfig(TIM1, TIM_OCPreload_Enable);
			TIM_OC3PreloadConfig(TIM1, TIM_OCPreload_Enable);
			TIM_CtrlPWMOutputs(TIM1, ENABLE);

    // 6. 使能预装载和启动定时器
    TIM_ARRPreloadConfig(TIM1, ENABLE);
    TIM_CtrlPWMOutputs(TIM1, ENABLE);
    TIM_Cmd(TIM1, ENABLE);
		

			
}

/**********************************************************************************************
//TIM8 PWM部分初始化 
//PWM输出初始化
//arr：自动重装值
//psc：时钟预分频数
TIMClock = 8400 0000
//硬件对应PWM456
***********************************************************************************************/
void TIM8_PWM_Init(u32 arr,u32 psc)//
{
	GPIO_InitTypeDef GPIO_InitStructure;
	TIM_TimeBaseInitTypeDef  TIM_TimeBaseStructure;
	TIM_OCInitTypeDef  TIM_OCInitStructure;
	TIM_BDTRInitTypeDef TIM_BDTRInitStructure;
	NVIC_InitTypeDef NVIC_InitStructure;
	
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM8,ENABLE);  	//TIM1时钟使能
/*PWM4*/	//C8 B1
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC, ENABLE); //使能PORTC时钟
	GPIO_PinAFConfig(GPIOC,GPIO_PinSource8,GPIO_AF_TIM8); //GPIOC8复用为定时器8 CH3
	
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE); //使能PORTB时钟
	GPIO_PinAFConfig(GPIOB,GPIO_PinSource1,GPIO_AF_TIM8); //GPIOA1复用为定时器8 CH3N
/*PWM5*/	//C7 B0	
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC, ENABLE); //使能PORTC时钟
	GPIO_PinAFConfig(GPIOC,GPIO_PinSource7,GPIO_AF_TIM8); //GPIOC7复用为定时器8 CH2
	
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE); //使能PORTB时钟
	GPIO_PinAFConfig(GPIOB,GPIO_PinSource0,GPIO_AF_TIM8); //GPIOA0复用为定时器8 CH2N
/*PWM6*/	//C6 A7
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC, ENABLE); //使能PORTC时钟
	GPIO_PinAFConfig(GPIOC,GPIO_PinSource6,GPIO_AF_TIM8); //GPIOC6复用为定时器8 CH1
	
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE); //使能PORTA时钟
	GPIO_PinAFConfig(GPIOA,GPIO_PinSource7,GPIO_AF_TIM8); //GPIOA7复用为定时器8 CH1N
	
	//CH3输出比较通道 GPIO 初始化
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_8;           //GPIOC8
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;        //复用功能
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;	//速度100MHz
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;      //推挽复用输出
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_DOWN;        //上拉
	GPIO_Init(GPIOC,&GPIO_InitStructure);              	//初始化PC
	
	//CH3N输出比较通道互补通道 GPIO 初始化
  GPIO_InitStructure.GPIO_Pin =  GPIO_Pin_1;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;      //推挽复用输出
  GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_DOWN;        //上拉
  GPIO_Init(GPIOB, &GPIO_InitStructure);
	
	//CH2输出比较通道 GPIO 初始化
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_7;           //GPIOC7
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;        //复用功能
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;	//速度100MHz
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;      //推挽复用输出
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_DOWN;        //上拉
	GPIO_Init(GPIOC,&GPIO_InitStructure);              	//初始化PC
	
	//CH2N输出比较通道互补通道 GPIO 初始化
  GPIO_InitStructure.GPIO_Pin =  GPIO_Pin_0;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;      //推挽复用输出
  GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_DOWN;        //上拉
  GPIO_Init(GPIOB, &GPIO_InitStructure);
	
	// CH1输出比较通道 GPIO 初始化
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6;           //GPIOC6
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;        //复用功能
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;	//速度100MHz
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;      //推挽复用输出
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_DOWN;        //上拉
	GPIO_Init(GPIOC,&GPIO_InitStructure);              	//初始化PC
	
	//CH1N输出比较通道互补通道 GPIO 初始化
  GPIO_InitStructure.GPIO_Pin =  GPIO_Pin_7;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;      //推挽复用输出
  GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_DOWN;        //上拉
  GPIO_Init(GPIOA, &GPIO_InitStructure);
	
	// 时基结构体初始化
	TIM_TimeBaseStructure.TIM_Prescaler= psc;  //定时器分频
	TIM_TimeBaseStructure.TIM_CounterMode=TIM_CounterMode_Up; //中央对其
	TIM_TimeBaseStructure.TIM_Period=arr;   //自动重装载值
	TIM_TimeBaseStructure.TIM_ClockDivision=TIM_CKD_DIV1; 
	TIM_TimeBaseStructure.TIM_RepetitionCounter= 0;// 重复计数器的值，没用到不用管
	TIM_TimeBaseInit(TIM8,&TIM_TimeBaseStructure);//初始化定时器8
	
	

	
	//初始化TIM8 Channel 互补PWM模式
	TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1; //选择定时器模式:TIM脉冲宽度调制模式2
 	TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;//比较输出使能
	TIM_OCInitStructure.TIM_OutputNState = TIM_OutputNState_Enable;// 互补输出使能
	TIM_OCInitStructure.TIM_Pulse = arr*0.5                                             ;// 设置占空比大小
	TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High;//输出极性:TIM输出比较极性低
	TIM_OCInitStructure.TIM_OCNPolarity = TIM_OCNPolarity_High;// 互补输出通道电平极性配置
	TIM_OCInitStructure.TIM_OCIdleState = TIM_OCIdleState_Reset;// 输出通道空闲电平极性配置
	TIM_OCInitStructure.TIM_OCNIdleState = TIM_OCNIdleState_Reset;// 互补输出通道空闲电平极性配置
	
	TIM_OC1Init(TIM8, &TIM_OCInitStructure);  //根据T指定的参数初始化外设TIM8 OC1 
	TIM_OC2Init(TIM8, &TIM_OCInitStructure);  //根据T指定的参数初始化外设TIM8 OC2
	TIM_OC3Init(TIM8, &TIM_OCInitStructure);  //根据T指定的参数初始化外设TIM8 OC3

	
  TIM_BDTRInitStructure.TIM_OSSRState = TIM_OSSRState_Enable;//TIM_OSSRState_Disable;
  TIM_BDTRInitStructure.TIM_OSSIState = TIM_OSSIState_Enable;//TIM_OSSRState_Disable;
  TIM_BDTRInitStructure.TIM_LOCKLevel = TIM_LOCKLevel_1;

  TIM_BDTRInitStructure.TIM_DeadTime = 25;
  TIM_BDTRInitStructure.TIM_Break = TIM_Break_Disable;
  //刹车禁用

  TIM_BDTRConfig(TIM8, &TIM_BDTRInitStructure);
	
			TIM_ARRPreloadConfig(TIM8,ENABLE);//ARPE使能
			
				TIM_CtrlPWMOutputs(TIM8, DISABLE);
			TIM_OC1PreloadConfig(TIM8, TIM_OCPreload_Enable);//预装载
			TIM_OC2PreloadConfig(TIM8, TIM_OCPreload_Enable);
			TIM_OC3PreloadConfig(TIM8, TIM_OCPreload_Enable);
			TIM_Cmd(TIM8, ENABLE);  //使能TIM1


	
} 


/**********************************************************************************************
//TIM4 PWM部分初始化 
//PWM输出初始化
//arr：自动重装值
//psc：时钟预分频数
TIMClock = 8400 0000
//硬件对应PWM78
//CH1与CH2互补 CH3与CH4 
***********************************************************************************************/
void TIM4_PWM_Init(u32 arr,u32 psc)
{

    GPIO_InitTypeDef GPIO_InitStruct;
    TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStruct;
    TIM_OCInitTypeDef TIM_OCInitStruct;

    // 1. 开启时钟
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM4, ENABLE);
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOD, ENABLE);

    // 2. 配置GPIO（TIM4通道1-4对应PD12-PD15）
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_12 | GPIO_Pin_13 | GPIO_Pin_14 | GPIO_Pin_15;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_100MHz;
    GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_UP;
    GPIO_Init(GPIOD, &GPIO_InitStruct);

    // 设置复用功能（TIM4）
    GPIO_PinAFConfig(GPIOD, GPIO_PinSource12, GPIO_AF_TIM4);
    GPIO_PinAFConfig(GPIOD, GPIO_PinSource13, GPIO_AF_TIM4);
    GPIO_PinAFConfig(GPIOD, GPIO_PinSource14, GPIO_AF_TIM4);
    GPIO_PinAFConfig(GPIOD, GPIO_PinSource15, GPIO_AF_TIM4);

    // 3. 配置定时器时基（中心对齐模式）
    TIM_TimeBaseInitStruct.TIM_Prescaler = psc;
    TIM_TimeBaseInitStruct.TIM_CounterMode = TIM_CounterMode_CenterAligned3; // 中心对齐模式1
    TIM_TimeBaseInitStruct.TIM_Period = arr;
    TIM_TimeBaseInitStruct.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseInit(TIM4, &TIM_TimeBaseInitStruct);

    // 4. 配置通道1（PWM1模式，占空比50%）

    TIM_OCInitStruct.TIM_OCMode = TIM_OCMode_PWM1;
    TIM_OCInitStruct.TIM_OutputState = TIM_OutputState_Enable;
		TIM_OCInitStruct.TIM_OCPolarity = TIM_OCPolarity_High;//输出极性:TIM输出比较极性低
   	TIM_OCInitStruct.TIM_OCIdleState = TIM_OCIdleState_Reset;// 输出通道空闲电平极性配置

		TIM_OC1Init(TIM4, &TIM_OCInitStruct);
    TIM_OC1PreloadConfig(TIM4, TIM_OCPreload_Enable);

    // 5. 配置通道2//防止没有死区烧坏mos

    TIM_OCInitStruct.TIM_Pulse = arr * 0.4;  
		TIM_OCInitStruct.TIM_OCPolarity = TIM_OCPolarity_Low;
    TIM_OC2Init(TIM4, &TIM_OCInitStruct);
    TIM_OC2PreloadConfig(TIM4, TIM_OCPreload_Enable);

    // 6. 配置通道3（复用通道1参数，极性反转）

    TIM_OCInitStruct.TIM_Pulse = arr * 0.5;
		TIM_OCInitStruct.TIM_OCPolarity = TIM_OCPolarity_High;
    TIM_OC3Init(TIM4, &TIM_OCInitStruct);
    TIM_OC3PreloadConfig(TIM4, TIM_OCPreload_Enable);

    // 7. 配置通道4（复用通道2参数，极性反转）

    TIM_OCInitStruct.TIM_Pulse = arr * 0.4;
		TIM_OCInitStruct.TIM_OCPolarity = TIM_OCPolarity_Low;
		TIM_OC4Init(TIM4, &TIM_OCInitStruct);
    TIM_OC4PreloadConfig(TIM4, TIM_OCPreload_Enable);
			//禁用输出
			TIM_CtrlPWMOutputs(TIM4, DISABLE);
    // 8. 使能ARR预装载和启动定时器
    TIM_ARRPreloadConfig(TIM4, ENABLE);
    TIM_Cmd(TIM4, ENABLE);


}


/**********************************************************************************************
//TIM3 PWM部分初始化 
//PWM输出初始化
//arr：自动重装值
//psc：时钟预分频数
TIMClock = 8400 0000
//硬件对应PWM78
//CH1与CH2互补
***********************************************************************************************/
void TIM3_PWM_Init(u32 arr,u32 psc)
{
	  GPIO_InitTypeDef GPIO_InitStruct;
    TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStruct;
    TIM_OCInitTypeDef TIM_OCInitStruct;

    // 1. 开启时钟
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);  // 改为TIM3
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE); // 改为GPIOB

    // 2. 配置GPIO（TIM3通道1-2对应PB4-PB5）
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_4 | GPIO_Pin_5;   // PB4 & PB5
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_100MHz;
    GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_UP;
    GPIO_Init(GPIOB, &GPIO_InitStruct);

    // 设置复用功能（TIM3）
    GPIO_PinAFConfig(GPIOB, GPIO_PinSource4, GPIO_AF_TIM3);  // PB4 -> TIM3_CH1
    GPIO_PinAFConfig(GPIOB, GPIO_PinSource5, GPIO_AF_TIM3);  // PB5 -> TIM3_CH2

    // 3. 配置定时器时基（中心对齐模式）
    TIM_TimeBaseInitStruct.TIM_Prescaler = psc;
    TIM_TimeBaseInitStruct.TIM_CounterMode = TIM_CounterMode_CenterAligned3;
    TIM_TimeBaseInitStruct.TIM_Period = arr;
    TIM_TimeBaseInitStruct.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseInit(TIM3, &TIM_TimeBaseInitStruct);  // 改为TIM3

    // 4. 配置通道1（PWM1模式，占空比50%）
    TIM_OCInitStruct.TIM_OCMode = TIM_OCMode_PWM1;
    TIM_OCInitStruct.TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCInitStruct.TIM_Pulse = arr * 0.5;
    TIM_OCInitStruct.TIM_OCPolarity = TIM_OCPolarity_High;
		   	TIM_OCInitStruct.TIM_OCIdleState = TIM_OCIdleState_Reset;// 输出通道空闲电平极性配置
    TIM_OC1Init(TIM3, &TIM_OCInitStruct);  // 通道1
    TIM_OC1PreloadConfig(TIM3, TIM_OCPreload_Enable);

    // 5. 配置通道2
    TIM_OCInitStruct.TIM_OCMode = TIM_OCMode_PWM1;  // 保持PWM2模式
    TIM_OCInitStruct.TIM_Pulse = arr * 0.4;
    TIM_OCInitStruct.TIM_OCPolarity = TIM_OCPolarity_Low;
    TIM_OC2Init(TIM3, &TIM_OCInitStruct);  // 通道2
    TIM_OC2PreloadConfig(TIM3, TIM_OCPreload_Enable);

					//禁用输出
			TIM_CtrlPWMOutputs(TIM3, DISABLE);
    // 6. 使能ARR预装载和启动定时器
    TIM_ARRPreloadConfig(TIM3, ENABLE);
    TIM_Cmd(TIM3, DISABLE);
}
/**********************************************************************************************
//TIM2 PWM部分初始化 
//PWM输出初始化
//arr：自动重装值
//psc：时钟预分频数
//TIMClock = 8400 0000
//硬件对应PWM78
//CH1与CH2互补 
***********************************************************************************************/
void TIM2_PWM_Init(u32 arr, u32 psc) 
{
    GPIO_InitTypeDef GPIO_InitStruct;
    TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStruct;
    TIM_OCInitTypeDef TIM_OCInitStruct;

    // 1. 开启时钟
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);  // 改为TIM2
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA | RCC_AHB1Periph_GPIOB, ENABLE); // 开启GPIOA和GPIOB时钟

    // 2. 配置GPIO（TIM2通道1-PA15，通道2-PB3）
    // 配置PA15
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_15;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_100MHz;
    GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_UP;
    GPIO_Init(GPIOA, &GPIO_InitStruct);

    // 配置PB3
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_3;
    GPIO_Init(GPIOB, &GPIO_InitStruct);

    // 设置复用功能（TIM2）
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource15, GPIO_AF_TIM2);  // PA15 -> TIM2_CH1
    GPIO_PinAFConfig(GPIOB, GPIO_PinSource3, GPIO_AF_TIM2);    // PB3  -> TIM2_CH2

    // 3. 配置定时器时基（中心对齐模式）
    TIM_TimeBaseInitStruct.TIM_Prescaler = psc;
    TIM_TimeBaseInitStruct.TIM_CounterMode = TIM_CounterMode_CenterAligned3;
    TIM_TimeBaseInitStruct.TIM_Period = arr;
    TIM_TimeBaseInitStruct.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseInit(TIM2, &TIM_TimeBaseInitStruct);  // 改为TIM2

    // 4. 配置通道1（PWM1模式，占空比50%）
    TIM_OCInitStruct.TIM_OCMode = TIM_OCMode_PWM1;
    TIM_OCInitStruct.TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCInitStruct.TIM_Pulse = arr * 0.5;
    TIM_OCInitStruct.TIM_OCPolarity = TIM_OCPolarity_High;
		   	TIM_OCInitStruct.TIM_OCIdleState = TIM_OCIdleState_Reset;// 输出通道空闲电平极性配置
    TIM_OC1Init(TIM2, &TIM_OCInitStruct);  // TIM2通道1
    TIM_OC1PreloadConfig(TIM2, TIM_OCPreload_Enable);

    // 5. 配置通道2（PWM1模式，占空比40%）
    TIM_OCInitStruct.TIM_OCMode = TIM_OCMode_PWM1;  // 保持PWM1模式
    TIM_OCInitStruct.TIM_Pulse = arr * 0.4;
    TIM_OCInitStruct.TIM_OCPolarity = TIM_OCPolarity_Low;
    TIM_OC2Init(TIM2, &TIM_OCInitStruct);  // TIM2通道2
    TIM_OC2PreloadConfig(TIM2, TIM_OCPreload_Enable);


			//禁用输出
			TIM_CtrlPWMOutputs(TIM2, DISABLE);
    // 6. 使能ARR预装载和启动定时器
    TIM_ARRPreloadConfig(TIM2, ENABLE);
    TIM_Cmd(TIM2, DISABLE);  // 保持禁用状态（按需启用）
}

void TIM5_PWM_Init(u32 arr, u32 psc) 
 {
    GPIO_InitTypeDef GPIO_InitStruct;
    TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStruct;
    TIM_OCInitTypeDef TIM_OCInitStruct;

    // 1. 开启时钟
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM5, ENABLE);
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);

    // 2. 配置GPIO（PA0~PA3复用为TIM5_CH1~CH4）
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1 | GPIO_Pin_2 | GPIO_Pin_3;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_100MHz;
    GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_UP;
    GPIO_Init(GPIOA, &GPIO_InitStruct);

	  // 设置复用功能（TIM5）
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource0, GPIO_AF_TIM5); // PA0 -> TIM5_CH1
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource1, GPIO_AF_TIM5); // PA1 -> TIM5_CH2
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource2, GPIO_AF_TIM5); // PA2 -> TIM5_CH3
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource3, GPIO_AF_TIM5); // PA3 -> TIM5_CH4
		
    // 3. 配置定时器时基
    TIM_TimeBaseInitStruct.TIM_Prescaler = psc;
    TIM_TimeBaseInitStruct.TIM_CounterMode = TIM_CounterMode_CenterAligned3; // 向上计数模式
    TIM_TimeBaseInitStruct.TIM_Period = arr;
    TIM_TimeBaseInitStruct.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseInit(TIM5, &TIM_TimeBaseInitStruct);

    // 4. 配置通道1~4为PWM模式
    TIM_OCInitStruct.TIM_OCMode = TIM_OCMode_PWM1;
    TIM_OCInitStruct.TIM_OutputState = TIM_OutputState_Enable;
		TIM_OCInitStruct.TIM_OCIdleState = TIM_OCIdleState_Reset;// 输出通道空闲电平极性配置
    
    // 通道1（PA0）
    TIM_OCInitStruct.TIM_Pulse = 0; // 初始占空比为0
		TIM_OCInitStruct.TIM_OCPolarity = TIM_OCPolarity_High;
    TIM_OC1Init(TIM5, &TIM_OCInitStruct);
    TIM_OC1PreloadConfig(TIM5, TIM_OCPreload_Enable);

    // 通道2（PA1）
    TIM_OCInitStruct.TIM_Pulse = 0;
		TIM_OCInitStruct.TIM_OCPolarity = TIM_OCPolarity_Low;
    TIM_OC2Init(TIM5, &TIM_OCInitStruct);
    TIM_OC2PreloadConfig(TIM5, TIM_OCPreload_Enable);

    // 通道3（PA2）
    TIM_OCInitStruct.TIM_Pulse = 0;
		TIM_OCInitStruct.TIM_OCPolarity = TIM_OCPolarity_High;
    TIM_OC3Init(TIM5, &TIM_OCInitStruct);
    TIM_OC3PreloadConfig(TIM5, TIM_OCPreload_Enable);

    // 通道4（PA3）
    TIM_OCInitStruct.TIM_Pulse = 0;
		TIM_OCInitStruct.TIM_OCPolarity = TIM_OCPolarity_Low;
    TIM_OC4Init(TIM5, &TIM_OCInitStruct);
    TIM_OC4PreloadConfig(TIM5, TIM_OCPreload_Enable);

					//禁用输出
			TIM_CtrlPWMOutputs(TIM5, DISABLE);

    // 5. 使能ARR预装载和启动定时器
    TIM_ARRPreloadConfig(TIM5, ENABLE);
    TIM_Cmd(TIM5, DISABLE);
}




u32 pulse1=0,pulse2=0;


// PWM设置函数（0-100）(小数点保留一位)
void PWM1_Out(float Duty)
{		
		u32 pulse = Duty*(TIM1->ARR+1);            
    TIM_SetCompare1(TIM1, pulse);
}

void PWM2_Out(float Duty)
{
		u32 pulse = Duty* (TIM1->ARR+1);
    TIM_SetCompare2(TIM1, pulse);

}

void PWM3_Out(float Duty)
{
	u32 pulse = Duty* (TIM1->ARR+1);
  TIM_SetCompare3(TIM1, pulse);
}
void PWM4_Out(float Duty)
{
	u32 pulse = Duty* (TIM8->ARR+1);
	TIM_SetCompare3(TIM8,pulse ); 
}
void PWM5_Out(float Duty)
{	
	u32 pulse = Duty* (TIM8->ARR+1);
	TIM_SetCompare2(TIM8,pulse ); 
}
void PWM6_Out(float Duty)
{
	u32 pulse = Duty* (TIM8->ARR+1);
	TIM_SetCompare1(TIM8,pulse ); 
}

void PWM1_2_Out(float Duty1,float Duty2)
{
	u32 pulse1 = Duty1*(TIM1->ARR+1);   
	u32 pulse2 = Duty2*(TIM1->ARR+1);            
	
	TIM_SetCompare1(TIM1,pulse1);
	TIM_SetCompare1(TIM1,pulse2);

	printf("%d,%d\n",pulse1,pulse2);
}
/*通用定时器的模拟通道
Duty 0.0~100.0 (百分数)
Dead_Duty 0.00~100.00（百分数）
*/
void PWM7_Out(float Duty,float Dead_Duty)//Deadtime就是占空比
{
	u32 pulse = Duty * (TIM4->ARR+1) ;
	u32 Dead_pulse = Dead_Duty*(TIM4->ARR+1);
	TIM_Cmd(TIM4, ENABLE);  //使能TIM
  TIM_SetCompare1(TIM4, pulse - Dead_pulse);
	TIM_SetCompare2(TIM4,	pulse + Dead_pulse);
}
//TIM4的CH3 CH4//极性相反那么
void PWM8_Out(float Duty,float Dead_Duty)
{
	u32 pulse = Duty * (TIM4->ARR+1) ;
	u32 Dead_pulse = Dead_Duty*(TIM4->ARR+1);
	TIM_Cmd(TIM4, ENABLE);  //使能TIM
	//Compare就是哪个极性电平作为占空比
	//ch3高极性，ch4低
	TIM_SetCompare3(TIM4, pulse - Dead_pulse);
	TIM_SetCompare4(TIM4,	pulse + Dead_pulse);
}

//TIM3CH1 CH2
void PWM9_Out(float Duty,float Dead_Duty)
{
	u32 pulse = Duty * (TIM3->ARR+1) ;
	u32 Dead_pulse = Dead_Duty*(TIM3->ARR+1);
	TIM_Cmd(TIM3, ENABLE);  //使能TIM
	TIM_SetCompare1(TIM3, pulse - Dead_pulse);
	TIM_SetCompare2(TIM3 ,pulse + Dead_pulse);
}
//TIM2CH1 CH2
void PWM10_Out(float Duty,float Dead_Duty)
{
	u32 pulse = Duty * (TIM2->ARR+1) ;
	u32 Dead_pulse = Dead_Duty*(TIM2->ARR+1);
	TIM_Cmd(TIM2, ENABLE);  //使能TIM
	TIM_SetCompare1(TIM2, pulse - Dead_pulse);
	TIM_SetCompare2(TIM2 ,pulse + Dead_pulse);
}
//TIM5CH1 CH2
void PWM11_Out(float Duty,float Dead_Duty)
{
	u32 pulse = Duty * (TIM5->ARR+1) ;
	u32 Dead_pulse = Dead_Duty*(TIM5->ARR+1);
	TIM_Cmd(TIM5, ENABLE);  //使能TIM
	TIM_SetCompare1(TIM5, pulse - Dead_pulse);
	TIM_SetCompare2(TIM5 ,pulse + Dead_pulse);
}
//TIM5CH1 CH2
void PWM12_Out(float Duty,float Dead_Duty)
{
	u32 pulse = Duty * (TIM5->ARR+1) ;
	u32 Dead_pulse = Dead_Duty*(TIM5->ARR+1);
	TIM_Cmd(TIM5, ENABLE);  //使能TIM
	TIM_SetCompare3(TIM5, pulse - Dead_pulse);
	TIM_SetCompare4(TIM5 ,pulse + Dead_pulse);
}



//void CtrlPWM1Outputs(uint8_t mode)
//{
//	 if(mode==1)
//	 {
//		  // 开启PWM通道
//			TIM_OC1PreloadConfig(TIM1, TIM_OCPreload_Enable);//预装载
//			TIM_OC2PreloadConfig(TIM1, TIM_OCPreload_Enable);
//			TIM_CtrlPWMOutputs(TIM1, ENABLE);  
//			PWM_flag1=1;
//	 }
//	 else
//	 {
//		  // 关闭所有PWM输出
//		  PWM_flag1=0;
//			TIM_OC1PreloadConfig(TIM1, TIM_OCPreload_Disable);//预装载
//			TIM_OC2PreloadConfig(TIM1, TIM_OCPreload_Disable);
//			TIM_CtrlPWMOutputs(TIM1, DISABLE);
//	 }
//}


//void CtrlPWM8Outputs(uint8_t mode)
//{
//	 if(mode==1)
//	 {
//		  // 开启PWM通道
//			TIM_OC1PreloadConfig(TIM8, TIM_OCPreload_Enable);//预装载
//			TIM_OC2PreloadConfig(TIM8, TIM_OCPreload_Enable);
//			TIM_CtrlPWMOutputs(TIM8, ENABLE);  
//			PWM_flag2=1;
//	 }
//	 else
//	 {
//		  // 关闭所有PWM输出
//		  PWM_flag2=0;
//			TIM_OC1PreloadConfig(TIM8, TIM_OCPreload_Disable);//预装载
//			TIM_OC2PreloadConfig(TIM8, TIM_OCPreload_Disable);
//			TIM_CtrlPWMOutputs(TIM8, DISABLE);
//	 }
//}






