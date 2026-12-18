#include "led.h"
#include "usart.h"
#include "Matrix_pwm.h"
//高级定时器168M，低级定时器84M
// 共用参数定义
//矩阵变换器定时器使用
#define PWM_FREQ 10000    // 目标频率10kHz
#define CLOCK_FREQ 4200000 // 168M主频率/（主定时器ARR）/（中央对齐模式倍频率）

// 计算ARR和PSC（示例值）
uint32_t arr = (CLOCK_FREQ / PWM_FREQ) - 1;
uint16_t psc = 1 - 1;


/*以下代码是不同定时器进行同相运行*/
void PWM_Out(uint16_t PWMx, float Duty, float Dead_Duty) 
{
    TIM_TypeDef* TIMx = NULL;
    uint32_t pulse, Dead_pulse;
		//保证同开同关
		TIM_Cmd(TIM2,DISABLE);
    // 参数有效性检查
    if (Duty < 0.0f || Duty > 1.0f) return;
    if (Dead_Duty < 0.0f || Dead_Duty > 1.0f) return;

    switch (PWMx) 
			{
        // 单通道PWM输出
        case PWM1: 
            TIMx = TIM1;
						TIM_Cmd(TIMx, DISABLE);
						TIM_SetCounter(TIMx,0);
            pulse = Duty* (TIMx->ARR + 1);
            TIM_SetCompare1(TIMx, pulse);
						TIM_Cmd(TIMx, ENABLE);
            break;
        
        case PWM2:
            TIMx = TIM1;
						TIM_Cmd(TIMx, DISABLE);
            pulse = Duty  * (TIMx->ARR + 1) ;
            TIM_SetCompare2(TIMx, pulse);
						TIM_Cmd(TIMx, ENABLE);
            break;

        case PWM3:
            TIMx = TIM1;
						TIM_Cmd(TIMx, DISABLE);
						pulse = Duty  * (TIMx->ARR + 1) ;
            TIM_SetCompare3(TIMx, pulse);
						TIM_Cmd(TIMx, ENABLE);
            break;
				case PWM4:
            TIMx = TIM8;
						TIM_Cmd(TIMx, DISABLE);
            pulse = Duty  * (TIMx->ARR + 1) ;
            TIM_SetCompare3(TIMx, pulse);
						TIM_Cmd(TIMx, ENABLE);
            break;
			  case PWM5:
            TIMx = TIM8;
						TIM_Cmd(TIMx, DISABLE);
            pulse = Duty  * (TIMx->ARR + 1) ;
            TIM_SetCompare2(TIMx, pulse);
						TIM_Cmd(TIMx, ENABLE);
            break;
	      case PWM6:
            TIMx = TIM8;
						TIM_Cmd(TIMx, DISABLE);
            pulse = Duty  * (TIMx->ARR + 1) ;
            TIM_SetCompare1(TIMx, pulse);
						TIM_Cmd(TIMx, ENABLE);
            break;

        // 通用互补
        case PWM7: 
            TIMx = TIM4;
            TIM_Cmd(TIMx, DISABLE);
						TIM_SetCounter(TIMx,0);
						pulse = Duty  * (TIMx->ARR + 1) ;
            Dead_pulse = Dead_Duty  * (TIMx->ARR + 1) ;
            TIM_SetCompare1(TIMx, pulse - Dead_pulse);
            TIM_SetCompare2(TIMx, pulse + Dead_pulse);	//注意是CH2的低极性的，所以低电平的宽窄就是占空比
						TIM_Cmd(TIMx, ENABLE);
            break;

				case PWM8: 
            TIMx = TIM4;
            TIM_Cmd(TIMx, DISABLE);
						pulse = Duty  * (TIMx->ARR + 1) ;
            Dead_pulse = Dead_Duty  * (TIMx->ARR + 1) ;
            TIM_SetCompare3(TIMx, pulse - Dead_pulse);
            TIM_SetCompare4(TIMx, pulse + Dead_pulse);
						TIM_Cmd(TIMx, ENABLE);
            break;
        case PWM9: 
            TIMx = TIM3;
            TIM_Cmd(TIMx, DISABLE);
						pulse = Duty  * (TIMx->ARR + 1) ;
            Dead_pulse = Dead_Duty  * (TIMx->ARR + 1) ;
            TIM_SetCompare1(TIMx, pulse - Dead_pulse);
            TIM_SetCompare2(TIMx, pulse + Dead_pulse);
						TIM_Cmd(TIMx, ENABLE);
            break;
//        case PWM10: 
//            TIMx = TIM2;
//            TIM_Cmd(TIMx, DISABLE);
//						pulse = Duty  * (TIMx->ARR + 1) ;
//            Dead_pulse = Dead_Duty  * (TIMx->ARR + 1) ;
//            TIM_SetCompare1(TIMx, pulse - Dead_pulse);
//            TIM_SetCompare2(TIMx, pulse + Dead_pulse);
//						TIM_Cmd(TIMx, ENABLE);
            break;
        case PWM11: 
            TIMx = TIM5;
            TIM_Cmd(TIMx, DISABLE);
						pulse = Duty  * (TIMx->ARR + 1) ;
            Dead_pulse = Dead_Duty  * (TIMx->ARR + 1) ;
            TIM_SetCompare1(TIMx, pulse - Dead_pulse);
            TIM_SetCompare2(TIMx, pulse + Dead_pulse);
						TIM_Cmd(TIMx, ENABLE);
            break;
        case PWM12: 
            TIMx = TIM5;
            TIM_Cmd(TIMx, DISABLE);
						pulse = Duty  * (TIMx->ARR + 1) ;
            Dead_pulse = Dead_Duty  * (TIMx->ARR + 1) ;
            TIM_SetCompare3(TIMx, pulse - Dead_pulse);
            TIM_SetCompare4(TIMx, pulse + Dead_pulse);
						TIM_Cmd(TIMx, ENABLE);
            break;
				
				
        default:
            return;
    }
	//TIM_Cmd(TIM2,ENABLE);
}

                
/*定时器2触发定时器1和8*/
//主频率168 000 000
void TIM2_Master_Config(void) 
{
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStruct;
    TIM_OCInitTypeDef TIM_OCInitStruct;

    // 时钟使能
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);

    // 时基配置
    TIM_TimeBaseStruct.TIM_Prescaler = 1-1;
    TIM_TimeBaseStruct.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseStruct.TIM_Period = 10-1;
    TIM_TimeBaseStruct.TIM_ClockDivision = TIM_CKD_DIV1;
		TIM_TimeBaseStruct.TIM_RepetitionCounter=0;
    TIM_TimeBaseInit(TIM2, &TIM_TimeBaseStruct);

	
	
    // 主模式配置：更新事件触发TRGO
    TIM_SelectOutputTrigger(TIM2, TIM_TRGOSource_Update);
    TIM_SelectMasterSlaveMode(TIM2, TIM_MasterSlaveMode_Enable);

    // 启动定时器
    TIM_Cmd(TIM2, DISABLE);
}


void TIM1_Slave_Config(void) 
{
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStruct;
		TIM_OCInitTypeDef	TIM_OCInitStruct;
		GPIO_InitTypeDef GPIO_InitStruct;    
		TIM_BDTRInitTypeDef TIM_BDTRInitStruct; 
    //时钟使能
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM1, ENABLE);
		RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOE, ENABLE);
  
		GPIO_InitStruct.GPIO_Pin = GPIO_Pin_8 | GPIO_Pin_9 | GPIO_Pin_10 | 
                              GPIO_Pin_11 | GPIO_Pin_12 | GPIO_Pin_13;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_100MHz;
    GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_UP;
    GPIO_Init(GPIOE, &GPIO_InitStruct);   
	
		 // 设置复用功能映射
    GPIO_PinAFConfig(GPIOE, GPIO_PinSource8, GPIO_AF_TIM1);  // CH1N
    GPIO_PinAFConfig(GPIOE, GPIO_PinSource9, GPIO_AF_TIM1);  // CH1
    GPIO_PinAFConfig(GPIOE, GPIO_PinSource10, GPIO_AF_TIM1); // CH2N
    GPIO_PinAFConfig(GPIOE, GPIO_PinSource11, GPIO_AF_TIM1); // CH2
    GPIO_PinAFConfig(GPIOE, GPIO_PinSource12, GPIO_AF_TIM1); // CH3N
    GPIO_PinAFConfig(GPIOE, GPIO_PinSource13, GPIO_AF_TIM1); // CH3                       
	
    // 时基配置（与主定时器同步）
    TIM_TimeBaseStruct.TIM_Prescaler = psc;
    TIM_TimeBaseStruct.TIM_Period = arr;
		TIM_TimeBaseStruct.TIM_ClockDivision=TIM_CKD_DIV1;
    TIM_TimeBaseStruct.TIM_CounterMode = TIM_CounterMode_CenterAligned3;
    TIM_TimeBaseStruct.TIM_RepetitionCounter = 0;
    TIM_TimeBaseInit(TIM1, &TIM_TimeBaseStruct);

    // 从模式配置：ITR1触发
    TIM_SelectInputTrigger(TIM1, TIM_TS_ITR1); // 连接TIM2的TRGO
    TIM_SelectSlaveMode(TIM1, TIM_SlaveMode_External1);
    TIM_SelectMasterSlaveMode(TIM1, TIM_MasterSlaveMode_Enable);

	    // 4. 输出比较配置（三通道PWM1模式）
    TIM_OCInitStruct.TIM_OCMode = TIM_OCMode_PWM1;
    TIM_OCInitStruct.TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCInitStruct.TIM_OutputNState = TIM_OutputNState_Enable;
    TIM_OCInitStruct.TIM_OCPolarity = TIM_OCPolarity_High;
    TIM_OCInitStruct.TIM_OCNPolarity = TIM_OCNPolarity_High;
    TIM_OCInitStruct.TIM_OCIdleState = TIM_OCIdleState_Set;
    TIM_OCInitStruct.TIM_OCNIdleState = TIM_OCNIdleState_Reset;
		

		
    // 通道1配置
    TIM_OCInitStruct.TIM_Pulse = 0; // 默认50%占空比
    TIM_OC1Init(TIM1, &TIM_OCInitStruct);
    TIM_OC1PreloadConfig(TIM1, TIM_OCPreload_Enable);

    // 通道2配置
    TIM_OCInitStruct.TIM_Pulse = 0; // 默认40%占空比
    TIM_OC2Init(TIM1, &TIM_OCInitStruct);
    TIM_OC2PreloadConfig(TIM1, TIM_OCPreload_Enable);

    // 通道3配置
    TIM_OCInitStruct.TIM_Pulse = 0; // 默认0%占空比
    TIM_OC3Init(TIM1, &TIM_OCInitStruct);
    TIM_OC3PreloadConfig(TIM1, TIM_OCPreload_Enable);

    // 5. 死区时间配置（单位：ns）
    TIM_BDTRInitStruct.TIM_OSSRState = TIM_OSSRState_Enable;
    TIM_BDTRInitStruct.TIM_OSSIState = TIM_OSSIState_Enable;
    TIM_BDTRInitStruct.TIM_LOCKLevel = TIM_LOCKLevel_1;
    TIM_BDTRInitStruct.TIM_DeadTime = 25;  // 约152ns @168MHz
    TIM_BDTRInitStruct.TIM_Break = TIM_Break_Disable;
    TIM_BDTRConfig(TIM1, &TIM_BDTRInitStruct);


    // 启动定时器
    TIM_ARRPreloadConfig(TIM1, ENABLE);
    TIM_CtrlPWMOutputs(TIM1, ENABLE);
    TIM_Cmd(TIM1, DISABLE);
}

void TIM8_Slave_Config(void) 
{
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStruct;
		GPIO_InitTypeDef GPIO_InitStructure;TIM_OCInitTypeDef  
		TIM_OCInitStructure;TIM_BDTRInitTypeDef TIM_BDTRInitStructure;
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM8, ENABLE);

		RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM8,ENABLE);  	//TIM1时钟使能	
		RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE); //使能PORTB时钟	
		RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC, ENABLE); //使能PORTC时钟	
		RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE); //使能PORTA时钟	

    

		
	//CH3输出比较通道 GPIO 初始化
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_8;           //GPIOC8
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;        //复用功能
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;	//速度100MHz
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;      //推挽复用输出
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;        //上拉
	GPIO_Init(GPIOC,&GPIO_InitStructure);              	//初始化PC
	
	//CH3N输出比较通道互补通道 GPIO 初始化
  GPIO_InitStructure.GPIO_Pin =  GPIO_Pin_1;
  GPIO_Init(GPIOB, &GPIO_InitStructure);	
	//CH2输出比较通道 GPIO 初始化
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_7;           //GPIOC7
	GPIO_Init(GPIOC,&GPIO_InitStructure);              	//初始化PC	
	//CH2N输出比较通道互补通道 GPIO 初始化
  GPIO_InitStructure.GPIO_Pin =  GPIO_Pin_0;
  GPIO_Init(GPIOB, &GPIO_InitStructure);	
	// CH1输出比较通道 GPIO 初始化
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6;           //GPIOC6
	GPIO_Init(GPIOC,&GPIO_InitStructure);              	//初始化PC
	//CH1N输出比较通道互补通道 GPIO 初始化
  GPIO_InitStructure.GPIO_Pin =  GPIO_Pin_7;
  GPIO_Init(GPIOA, &GPIO_InitStructure);
	

	GPIO_PinAFConfig(GPIOC,GPIO_PinSource8,GPIO_AF_TIM8); //GPIOC8复用为定时器8 CH3
	GPIO_PinAFConfig(GPIOA,GPIO_PinSource1,GPIO_AF_TIM8); //GPIOA1复用为定时器8 CH3N
	GPIO_PinAFConfig(GPIOC,GPIO_PinSource7,GPIO_AF_TIM8); //GPIOC7复用为定时器8 CH2
	GPIO_PinAFConfig(GPIOA,GPIO_PinSource0,GPIO_AF_TIM8); //GPIOA0复用为定时器8 CH2N
	GPIO_PinAFConfig(GPIOC,GPIO_PinSource6,GPIO_AF_TIM8); //GPIOC6复用为定时器8 CH1
	GPIO_PinAFConfig(GPIOA,GPIO_PinSource7,GPIO_AF_TIM8); //GPIOA7复用为定时器8 CH1N
	
	
	// 时基配置（与主定时器同步）
    TIM_TimeBaseStruct.TIM_Prescaler = psc;
    TIM_TimeBaseStruct.TIM_Period = arr;
    TIM_TimeBaseStruct.TIM_CounterMode = TIM_CounterMode_CenterAligned3;
    TIM_TimeBaseStruct.TIM_RepetitionCounter = 0;
		TIM_TimeBaseStruct.TIM_ClockDivision=TIM_CKD_DIV1;
    TIM_TimeBaseInit(TIM8, &TIM_TimeBaseStruct);

    // 从模式配置：ITR1触发
    TIM_SelectInputTrigger(TIM8, TIM_TS_ITR1); // 连接TIM2的TRG1
    TIM_SelectSlaveMode(TIM8, TIM_SlaveMode_External1);
    TIM_SelectMasterSlaveMode(TIM8, TIM_MasterSlaveMode_Enable);
	
	//初始化TIM8 Channel 互补PWM模式
	TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1; //选择定时器模式:TIM脉冲宽度调制模式2
 	TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;//比较输出使能
	TIM_OCInitStructure.TIM_OutputNState = TIM_OutputNState_Enable;// 互补输出使能
	TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High;//输出极性:TIM输出比较极性低
	TIM_OCInitStructure.TIM_OCNPolarity = TIM_OCNPolarity_High;// 互补输出通道电平极性配置
	TIM_OCInitStructure.TIM_OCIdleState = TIM_OCIdleState_Set;// 输出通道空闲电平极性配置
	TIM_OCInitStructure.TIM_OCNIdleState = TIM_OCNIdleState_Reset;// 互补输出通道空闲电平极性配置
	
	
	TIM_OCInitStructure.TIM_Pulse = 0;  
	TIM_OC1Init(TIM8, &TIM_OCInitStructure);  //根据T指定的参数初始化外设TIM8 OC1
	TIM_OC1PreloadConfig(TIM8, TIM_OCPreload_Enable);  //使能TIM8在CCR1上的预装载寄存器
	
	TIM_OCInitStructure.TIM_Pulse = 0;
	TIM_OC2Init(TIM8, &TIM_OCInitStructure);  //根据T指定的参数初始化外设TIM8 OC2
	TIM_OC2PreloadConfig(TIM8, TIM_OCPreload_Enable);  //使能TIM8在CCR1上的预装载寄存器
	
	TIM_OCInitStructure.TIM_Pulse = 0;
	TIM_OC3Init(TIM8, &TIM_OCInitStructure);  //根据T指定的参数初始化外设TIM8 OC3
	TIM_OC3PreloadConfig(TIM8, TIM_OCPreload_Enable);  //使能TIM8在CCR1上的预装载寄存器
	
	
  TIM_BDTRInitStructure.TIM_OSSRState = TIM_OSSRState_Enable;//TIM_OSSRState_Disable;
  TIM_BDTRInitStructure.TIM_OSSIState = TIM_OSSIState_Enable;//TIM_OSSRState_Disable;
  TIM_BDTRInitStructure.TIM_LOCKLevel = TIM_LOCKLevel_1;
  TIM_BDTRInitStructure.TIM_DeadTime = 25;
  TIM_BDTRInitStructure.TIM_Break = TIM_Break_Disable;
  TIM_BDTRConfig(TIM8, &TIM_BDTRInitStructure);
	




		
		TIM_ARRPreloadConfig(TIM8,ENABLE);//ARPE使能
	// 主输出使能，当使用的是通用定时器时，这句不需要
		TIM_CtrlPWMOutputs(TIM8, ENABLE);

		TIM_Cmd(TIM8, DISABLE);

}


void TIM4_Slave_Config(void) 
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

		// 从模式配置：ITR1触发
    TIM_SelectInputTrigger(TIM4, TIM_TS_ITR1); // 连接TIM4的TRG1
    TIM_SelectSlaveMode(TIM4, TIM_SlaveMode_External1);
    TIM_SelectMasterSlaveMode(TIM4, TIM_MasterSlaveMode_Enable);

    // 4. 配置通道1（PWM1模式，占空比50%）
    TIM_OCInitStruct.TIM_OCMode = TIM_OCMode_PWM1;
    TIM_OCInitStruct.TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCInitStruct.TIM_Pulse = 0;  // 50%占空比
    TIM_OCInitStruct.TIM_OCPolarity = TIM_OCPolarity_High;
    TIM_OC1Init(TIM4, &TIM_OCInitStruct);
    TIM_OC1PreloadConfig(TIM4, TIM_OCPreload_Enable);

    // 5. 配置通道2//防止没有死区烧坏mos

    TIM_OCInitStruct.TIM_Pulse = 0;  
		TIM_OCInitStruct.TIM_OCPolarity = TIM_OCPolarity_Low;
    TIM_OC2Init(TIM4, &TIM_OCInitStruct);
    TIM_OC2PreloadConfig(TIM4, TIM_OCPreload_Enable);

    // 6. 配置通道3（复用通道1参数，极性反转）

    TIM_OCInitStruct.TIM_Pulse = 0;
		TIM_OCInitStruct.TIM_OCPolarity = TIM_OCPolarity_High;
    TIM_OC3Init(TIM4, &TIM_OCInitStruct);
    TIM_OC3PreloadConfig(TIM4, TIM_OCPreload_Enable);

    // 7. 配置通道4（复用通道2参数，极性反转）

    TIM_OCInitStruct.TIM_Pulse = 0;
		TIM_OCInitStruct.TIM_OCPolarity = TIM_OCPolarity_Low;
		TIM_OC4Init(TIM4, &TIM_OCInitStruct);
    TIM_OC4PreloadConfig(TIM4, TIM_OCPreload_Enable);

    // 8. 使能ARR预装载和启动定时器
    TIM_ARRPreloadConfig(TIM4, ENABLE);
    TIM_Cmd(TIM4, DISABLE);

}

void TIM5_Slave_Config(void) 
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
    TIM_TimeBaseInitStruct.TIM_CounterMode = TIM_CounterMode_CenterAligned3; 
    TIM_TimeBaseInitStruct.TIM_Period = arr;
    TIM_TimeBaseInitStruct.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseInit(TIM5, &TIM_TimeBaseInitStruct);

		// 从模式配置：ITR0触发
    TIM_SelectInputTrigger(TIM5, TIM_TS_ITR0); // 连接TIM4的TRG1
    TIM_SelectSlaveMode(TIM5, TIM_SlaveMode_External1);
    TIM_SelectMasterSlaveMode(TIM5, TIM_MasterSlaveMode_Enable);

    // 4. 配置通道1~4为PWM模式
    TIM_OCInitStruct.TIM_OCMode = TIM_OCMode_PWM1;
    TIM_OCInitStruct.TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCInitStruct.TIM_OCPolarity = TIM_OCPolarity_High;

    // 通道1（PA0）
    TIM_OCInitStruct.TIM_Pulse = 0; // 初始占空比为0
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

    // 5. 使能ARR预装载和启动定时器
    TIM_ARRPreloadConfig(TIM5, ENABLE);
    TIM_Cmd(TIM5, DISABLE);
}
void TIM3_Slave_Config(void) 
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

		// 从模式配置：ITR1触发
    TIM_SelectInputTrigger(TIM3, TIM_TS_ITR1); // 连接TIM4的TRG1
    TIM_SelectSlaveMode(TIM3, TIM_SlaveMode_External1);
    TIM_SelectMasterSlaveMode(TIM3, TIM_MasterSlaveMode_Enable);

    // 4. 配置通道1（PWM1模式，占空比50%）
    TIM_OCInitStruct.TIM_OCMode = TIM_OCMode_PWM1;
    TIM_OCInitStruct.TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCInitStruct.TIM_Pulse = 0;
    TIM_OCInitStruct.TIM_OCPolarity = TIM_OCPolarity_High;
    TIM_OC1Init(TIM3, &TIM_OCInitStruct);  // 通道1
    TIM_OC1PreloadConfig(TIM3, TIM_OCPreload_Enable);

    // 5. 配置通道2
    TIM_OCInitStruct.TIM_OCMode = TIM_OCMode_PWM1;  // 保持PWM2模式
    TIM_OCInitStruct.TIM_Pulse = 0;
    TIM_OCInitStruct.TIM_OCPolarity = TIM_OCPolarity_Low;
    TIM_OC2Init(TIM3, &TIM_OCInitStruct);  // 通道2
    TIM_OC2PreloadConfig(TIM3, TIM_OCPreload_Enable);

    // 6. 使能ARR预装载和启动定时器
    TIM_ARRPreloadConfig(TIM3, ENABLE);
    TIM_Cmd(TIM3, DISABLE);
}

void Master_Cmd(FunctionalState Newstate)
{
	if(Newstate==ENABLE)
	{
		TIM_Cmd(TIM2,ENABLE);
	}
	else
	{
		TIM_Cmd(TIM2,DISABLE);
	}
}