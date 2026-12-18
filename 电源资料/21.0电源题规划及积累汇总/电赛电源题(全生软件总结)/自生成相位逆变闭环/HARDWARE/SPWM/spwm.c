#include "spwm.h"

uint8_t PWM_flag1;
uint8_t PWM_flag2;

//高级定时器1SPWM配置
void TIM1_SPWM_Init(u32 arr, u32 psc)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    TIM_OCInitTypeDef TIM_OCStruct;
    TIM_BDTRInitTypeDef TIM_BDTRStruct;

    // 使能定时器1和GPIO时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM1, ENABLE);
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOE, ENABLE);

    // 将GPIO引脚复用为定时器功能
    // 主通道
    GPIO_PinAFConfig(GPIOE, GPIO_PinSource8, GPIO_AF_TIM1);  // TIM1_CH1
    GPIO_PinAFConfig(GPIOE, GPIO_PinSource9, GPIO_AF_TIM1);  // TIM1_CH2
    // 互补通道
    GPIO_PinAFConfig(GPIOE, GPIO_PinSource10, GPIO_AF_TIM1); // TIM1_CH1N
    GPIO_PinAFConfig(GPIOE, GPIO_PinSource11, GPIO_AF_TIM1); // TIM1_CH2N

    // 配置GPIO引脚
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_8 | GPIO_Pin_9 | GPIO_Pin_10 | GPIO_Pin_11;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;  // 推挽输出，适合PWM
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL; // 无上下拉，由外部电路决定
    GPIO_Init(GPIOE, &GPIO_InitStructure);
		
    // 定时器基本配置
	TIM_DeInit(TIM1);
    TIM_TimeBaseStructure.TIM_Prescaler = psc;      //定时器分频
    TIM_TimeBaseStructure.TIM_Period = arr;         //自动重装载值
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up; //向上计数模式
    TIM_TimeBaseInit(TIM1, &TIM_TimeBaseStructure);
    TIM_ITConfig(TIM1, TIM_IT_Update, ENABLE);
		
    // 配置第一路互补PWM (CH1和CH1N)
    TIM_OCStruct.TIM_OCMode = TIM_OCMode_PWM1;
    TIM_OCStruct.TIM_OutputState = TIM_OutputState_Enable;      // 主通道使能
    TIM_OCStruct.TIM_OutputNState = TIM_OutputNState_Enable;    // 互补通道使能
    TIM_OCStruct.TIM_OCPolarity = TIM_OCPolarity_High;          // 主通道高电平有效
    TIM_OCStruct.TIM_OCNPolarity = TIM_OCNPolarity_Low;         // 互补通道低电平有效（与主通道相反）
    TIM_OCStruct.TIM_OCIdleState = TIM_OCIdleState_Reset;
    TIM_OCStruct.TIM_OCNIdleState = TIM_OCNIdleState_Reset;
    TIM_OCStruct.TIM_Pulse = arr/2;     // 占空比50%
    TIM_OC1Init(TIM1, &TIM_OCStruct);   // 初始化通道1
    TIM_OC1PreloadConfig(TIM1, TIM_OCPreload_Enable);

    // 配置第二路互补PWM (CH2和CH2N)
    // 可以根据需要修改占空比，这里保持和第一路相同
    TIM_OCStruct.TIM_Pulse = arr/2;     // 占空比50%
    TIM_OC2Init(TIM1, &TIM_OCStruct);   // 初始化通道2
    TIM_OC2PreloadConfig(TIM1, TIM_OCPreload_Enable);

    // 配置死区时间和刹车功能
    TIM_BDTRStruct.TIM_OSSRState = TIM_OSSRState_Enable;
    TIM_BDTRStruct.TIM_OSSIState = TIM_OSSIState_Enable;
    TIM_BDTRStruct.TIM_LOCKLevel = TIM_LOCKLevel_1;
    TIM_BDTRStruct.TIM_DeadTime = 0x10; // 设置适当的死区时间，防止上下桥臂直通
    TIM_BDTRStruct.TIM_Break = TIM_Break_Disable;
    TIM_BDTRStruct.TIM_BreakPolarity = TIM_BreakPolarity_High;
    TIM_BDTRStruct.TIM_AutomaticOutput = TIM_AutomaticOutput_Enable; // 使能自动输出
    TIM_BDTRConfig(TIM1, &TIM_BDTRStruct);

    // 使能预装载寄存器
    TIM_ARRPreloadConfig(TIM1, ENABLE);
    
    // 使能定时器1
    TIM_Cmd(TIM1, ENABLE);
		
    // 使能主输出，这是输出互补PWM所必需的
    TIM_CtrlPWMOutputs(TIM1, ENABLE);
}

//高级定时器8SPWM配置
void TIM8_SPWM_Init(u32 arr, u32 psc)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    TIM_OCInitTypeDef TIM_OCStruct;
    TIM_BDTRInitTypeDef TIM_BDTRStruct;

    // 使能定时器1和GPIO时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM8, ENABLE);
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA | RCC_AHB1Periph_GPIOB | RCC_AHB1Periph_GPIOC, ENABLE);
		
    // 将GPIO引脚复用为定时器功能
	
		GPIO_PinAFConfig(GPIOC,GPIO_PinSource8,GPIO_AF_TIM8); //GPIOC8复用为定时器8 CH3
		GPIO_PinAFConfig(GPIOB,GPIO_PinSource1,GPIO_AF_TIM8); //GPIOb1复用为定时器8 CH3N
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource7, GPIO_AF_TIM8);
    GPIO_PinAFConfig(GPIOB, GPIO_PinSource0, GPIO_AF_TIM8);
    GPIO_PinAFConfig(GPIOC, GPIO_PinSource6, GPIO_AF_TIM8);
    GPIO_PinAFConfig(GPIOC, GPIO_PinSource7, GPIO_AF_TIM8);

    // 配置GPIO引脚
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_7; 
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_DOWN;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
		GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0| GPIO_Pin_1;
		GPIO_Init(GPIOB, &GPIO_InitStructure);
		GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6 | GPIO_Pin_7| GPIO_Pin_8;
		GPIO_Init(GPIOC, &GPIO_InitStructure);
		
    // 定时器基本配置
		TIM_DeInit(TIM8);
    TIM_TimeBaseStructure.TIM_Prescaler = psc;      //定时器分频
    TIM_TimeBaseStructure.TIM_Period = arr;         //自动重装载值
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up; //向上计数模式
    TIM_TimeBaseInit(TIM8, &TIM_TimeBaseStructure);
    TIM_ITConfig(TIM8,TIM_IT_Update,ENABLE);
		
    // PWM通道配置
    TIM_OCStruct.TIM_OCMode = TIM_OCMode_PWM1;
    TIM_OCStruct.TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCStruct.TIM_OutputNState = TIM_OutputNState_Enable;
    TIM_OCStruct.TIM_OCPolarity = TIM_OCPolarity_High;     //互补输出比较极性高
    TIM_OCStruct.TIM_OCNPolarity = TIM_OCPolarity_High;    //输出比较极性高
    TIM_OCStruct.TIM_OCIdleState = TIM_OCIdleState_Reset;  //当MOE=0重置输出比较空闲状态
    TIM_OCStruct.TIM_OCNIdleState = TIM_OCNIdleState_Reset;
    TIM_OCStruct.TIM_Pulse = arr/2;     /*占空比*/
    TIM_OCStruct.TIM_OutputState = TIM_OutputState_Enable;
		TIM_OCStruct.TIM_OutputNState = TIM_OutputNState_Enable;
    TIM_OC1Init(TIM8, &TIM_OCStruct);
    TIM_OC2Init(TIM8, &TIM_OCStruct);
		TIM_OC3Init(TIM8, &TIM_OCStruct);
		TIM_OC1PreloadConfig(TIM8, TIM_OCPreload_Enable); // 预装载
    TIM_OC2PreloadConfig(TIM8, TIM_OCPreload_Enable);
		TIM_OC3PreloadConfig(TIM8, TIM_OCPreload_Enable);
    /*自动输出使能，断开，死区时间和锁定配置
     *死区时间计算请参见参考手册*/
    TIM_BDTRStruct.TIM_OSSRState = TIM_OSSRState_Enable;
    TIM_BDTRStruct.TIM_OSSIState = TIM_OSSIState_Enable;
    TIM_BDTRStruct.TIM_LOCKLevel = TIM_LOCKLevel_1;
    TIM_BDTRStruct.TIM_DeadTime = 0x50;
    TIM_BDTRStruct.TIM_Break = TIM_Break_Disable;
    TIM_BDTRStruct.TIM_BreakPolarity = TIM_BreakPolarity_High;
    TIM_BDTRStruct.TIM_AutomaticOutput = TIM_AutomaticOutput_Disable;
    TIM_BDTRConfig(TIM8, &TIM_BDTRStruct);

    // 使能定时器8
    TIM_Cmd(TIM8, ENABLE);
		
//	  CtrlPWM8Outputs(0);   //关闭PWM输出
}

void CtrlPWM1Outputs(uint8_t mode)
{
	 if(mode==1)
	 {
		  // 开启PWM通道
			TIM_OC1PreloadConfig(TIM1, TIM_OCPreload_Enable);//预装载
			TIM_OC2PreloadConfig(TIM1, TIM_OCPreload_Enable);
			TIM_CtrlPWMOutputs(TIM1, ENABLE);  
			PWM_flag1=1;
	 }
	 else
	 {
		  // 关闭所有PWM输出
		  PWM_flag1=0;
			TIM_OC1PreloadConfig(TIM1, TIM_OCPreload_Disable);//预装载
			TIM_OC2PreloadConfig(TIM1, TIM_OCPreload_Disable);
			TIM_CtrlPWMOutputs(TIM1, DISABLE);
	 }
}


void CtrlPWM8Outputs(uint8_t mode)
{
	 if(mode==1)
	 {
		  // 开启PWM通道
			TIM_OC1PreloadConfig(TIM8, TIM_OCPreload_Enable);//预装载
			TIM_OC2PreloadConfig(TIM8, TIM_OCPreload_Enable);
			TIM_CtrlPWMOutputs(TIM8, ENABLE);  
			PWM_flag2=1;
	 }
	 else
	 {
		  // 关闭所有PWM输出
		  PWM_flag2=0;
			TIM_OC1PreloadConfig(TIM8, TIM_OCPreload_Disable);//预装载
			TIM_OC2PreloadConfig(TIM8, TIM_OCPreload_Disable);
			TIM_CtrlPWMOutputs(TIM8, DISABLE);
	 }
}

//通用定时器3中断初始化
//arr：自动重装值。
//psc：时钟预分频数
//定时器溢出时间计算方法:Tout=((arr+1)*(psc+1))/Ft us.
//Ft=定时器工作频率,单位:Mhz
//这里使用的是定时器3!
void TIM3_Int_Init(u16 arr,u16 psc)
{
	TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure;
	NVIC_InitTypeDef NVIC_InitStructure;
	
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3,ENABLE);  ///使能TIM3时钟
	
  TIM_TimeBaseInitStructure.TIM_Period = arr; 	//自动重装载值
	TIM_TimeBaseInitStructure.TIM_Prescaler=psc;  //定时器分频
	TIM_TimeBaseInitStructure.TIM_CounterMode=TIM_CounterMode_Up; //向上计数模式
	TIM_TimeBaseInitStructure.TIM_ClockDivision=TIM_CKD_DIV1; 
	
	TIM_TimeBaseInit(TIM3,&TIM_TimeBaseInitStructure);
	
	TIM_ITConfig(TIM3,TIM_IT_Update,ENABLE); //允许定时器3更新中断
	TIM_Cmd(TIM3,ENABLE); //使能定时器3
	
	NVIC_InitStructure.NVIC_IRQChannel=TIM3_IRQn; //定时器3中断
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority=0x01; //抢占优先级1
	NVIC_InitStructure.NVIC_IRQChannelSubPriority=0x03; //子优先级3
	NVIC_InitStructure.NVIC_IRQChannelCmd=ENABLE;
	NVIC_Init(&NVIC_InitStructure);
	
}

