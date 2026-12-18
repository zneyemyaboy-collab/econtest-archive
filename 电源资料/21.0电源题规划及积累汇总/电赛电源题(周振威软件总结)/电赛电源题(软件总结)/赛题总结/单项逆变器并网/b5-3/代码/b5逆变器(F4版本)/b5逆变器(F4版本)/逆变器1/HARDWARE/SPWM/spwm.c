#include "spwm.h"

uint16_t sinData[400];

//point 一个周期内的点数
//maxnum 最大值
void get_sin_tab1( uint16_t point, uint16_t maxnum )
{
    uint16_t i = 0, j = 0, k = 0;
    float hd = 0.0;        	//弧度
    float fz = 0.0;       	//峰值
    uint16_t tem = 0;
    j = point / 2;			//水平线位置 单片机没有负电压
    hd = PI / j;        	// π/2 内每一个点对应的弧度值
    k = maxnum / 2;      	//最大值一半
    for( i = 0; i < point; i++ )
    {     
		    fz = k * sin( hd * i )+200;					
        tem = ( uint16_t )fz ;						
        sinData[i] = tem;
    }
}


void Sin_out(float out_fre,float carrier_fre)
{

    u16 i=0;
    u16 output_num=400;
    float sin_buff[400];
    for(i=0;i<output_num;i++)
    {
        sin_buff[i]=sin(2.0f*PI/output_num*i)*4200+4200.0f;
        sinData[i]=sin_buff[i];
    }
}

//高级定时器1SPWM配置
void TIM1_SPWM_Init(u32 arr, u32 psc)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    TIM_OCInitTypeDef TIM_OCStruct;
    NVIC_InitTypeDef NVIC_InitStructure;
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
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_8 | GPIO_Pin_9 | GPIO_Pin_10 | GPIO_Pin_11; // PE9, PE11, PE13
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;
    GPIO_Init(GPIOE, &GPIO_InitStructure);
		
    // 定时器基本配置
		TIM_DeInit(TIM1);
    TIM_TimeBaseStructure.TIM_Prescaler = psc-1;      //定时器分频
    TIM_TimeBaseStructure.TIM_Period = arr-1;         //自动重装载值
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up; //向上计数模式
    TIM_TimeBaseInit(TIM1, &TIM_TimeBaseStructure);
    TIM_ITConfig(TIM1,TIM_IT_Update,ENABLE);
		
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
    TIM_OC1Init(TIM1, &TIM_OCStruct);
    TIM_OCStruct.TIM_OCMode = TIM_OCMode_PWM2;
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

    // 配置定时器1中断
    NVIC_InitStructure.NVIC_IRQChannel = TIM1_UP_TIM10_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0x01;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0x01;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    // 使能定时器1更新中断
    TIM_ITConfig(TIM1, TIM_IT_Update, ENABLE);
    // 使能定时器1
    TIM_Cmd(TIM1, ENABLE);
		
	  TIM_CtrlPWMOutputs(TIM1, ENABLE);   //关闭PWM输出
}

//设置定时器1占空比
void PWM_SetCompare1(uint16_t Compare1)//通道一
{
	  TIM_SetCompare1(TIM1,Compare1);//0~ARR
}


