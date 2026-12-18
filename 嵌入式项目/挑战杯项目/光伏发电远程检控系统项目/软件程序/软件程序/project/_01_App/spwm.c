#include "spwm.h"
#include "math.h"

u16 Wave_data[Wave_len];
//u16 Wave_len=Wave_Max_len/50;

void TIM1_PWM_Init(u32 arr,u32 psc,u16 deadtime)//PA9->H1  PB0->L1
{
	
		GPIO_InitTypeDef GPIO_InitStructure;
		TIM_TimeBaseInitTypeDef  TIM_TimeBaseStructure;
		TIM_OCInitTypeDef  TIM_OCInitStructure;
		TIM_BDTRInitTypeDef TIM_BDTRInitStruct;
		NVIC_InitTypeDef NVIC_InitStruct;
	
		RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM1,ENABLE);  	//TIM1时钟使能    
		RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE); 	
		RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE); 	
	  RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOG, ENABLE);

		GPIO_PinAFConfig(GPIOA,GPIO_PinSource9,GPIO_AF_TIM1); 
		GPIO_PinAFConfig(GPIOB,GPIO_PinSource0,GPIO_AF_TIM1);//复用定时器
	
		GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0;        
		GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;       //复用功能
		GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;	//速度100MHz
		GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;      //推挽复用输出
		GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;        //上拉
		GPIO_Init(GPIOB,&GPIO_InitStructure);              
	
		GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9;         
		GPIO_Init(GPIOA,&GPIO_InitStructure);   
		
		GPIO_InitStructure.GPIO_Pin = GPIO_Pin_15;    
		GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;      
		GPIO_Init(GPIOG,&GPIO_InitStructure);

		GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;         
		GPIO_Init(GPIOA,&GPIO_InitStructure);   
		
		TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1; //死区控制用。
		TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;  //计数器方向
		TIM_TimeBaseStructure.TIM_Prescaler =0;   //预分频Timer clock = sysclock /(TIM_Prescaler+1) = 168M
		TIM_TimeBaseStructure.TIM_RepetitionCounter = 0;
		TIM_TimeBaseStructure.TIM_Period = arr - 1;    //转载值Period = (TIM counter clock / TIM output clock) - 1 = 20K
		TIM_TimeBaseInit(TIM1,&TIM_TimeBaseStructure);
	
		TIM_BDTRInitStruct.TIM_AutomaticOutput = TIM_AutomaticOutput_Enable;//使能自动输出功能
		TIM_BDTRInitStruct.TIM_Break = TIM_Break_Disable;//刹车功能使能
		TIM_BDTRInitStruct.TIM_BreakPolarity = TIM_BreakPolarity_High;//刹车输入管脚极性
		TIM_BDTRInitStruct.TIM_DeadTime = 5;					//当前设置下的死区时间计算公式为：TIM_DeadTime/定时器输入时钟
		TIM_BDTRInitStruct.TIM_LOCKLevel = TIM_LOCKLevel_1;//锁电平参数
		TIM_BDTRInitStruct.TIM_OSSIState = TIM_OSSIState_Enable;//空闲模式下输出使能
		TIM_BDTRInitStruct.TIM_OSSRState = TIM_OSSRState_Enable;//运行模式下输出使能
		TIM_BDTRConfig(TIM1, &TIM_BDTRInitStruct);
//	
//		TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1;
//		TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;//允许OCx输出到对应的引脚
//		TIM_OCInitStructure.TIM_OutputNState = TIM_OutputNState_Enable;//互补输出 OCxN输出到对应的引脚
//		TIM_OCInitStructure.TIM_Pulse = arr/2;
//		TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High;//设置输出极性
//		TIM_OCInitStructure.TIM_OCNPolarity = TIM_OCNPolarity_High;//设置互补输出极性，TIM_OCNPolarity_High时输出反相
//		TIM_OCInitStructure.TIM_OCIdleState = TIM_OCIdleState_Set;//选择空闲状态得非工作状态
//		TIM_OCInitStructure.TIM_OCNIdleState = TIM_OCNIdleState_Reset;//选择互补状态下得非工作状态
//		TIM_OC1Init(TIM1,&TIM_OCInitStructure);
	
		TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1;//小于ccrx为有效
		TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;//允许OCx输出到对应的引脚
		TIM_OCInitStructure.TIM_OutputNState = TIM_OutputNState_Enable;//互补输出 OCxN输出到对应的引脚
		TIM_OCInitStructure.TIM_Pulse = arr/2;
		TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High;//设置输出极性
		TIM_OCInitStructure.TIM_OCNPolarity = TIM_OCNPolarity_High;//设置互补输出极性，TIM_OCNPolarity_High时输出反相
		TIM_OCInitStructure.TIM_OCIdleState = TIM_OCIdleState_Set;//选择空闲状态得非工作状态
		TIM_OCInitStructure.TIM_OCNIdleState = TIM_OCNIdleState_Reset;//选择互补状态下得非工作状态
		TIM_OC2Init(TIM1,&TIM_OCInitStructure);
		
		TIM_OC1PreloadConfig(TIM1, TIM_OCPreload_Enable);  //使能TIM1在CCR1上的预装载寄存器
		TIM_OC2PreloadConfig(TIM1, TIM_OCPreload_Enable);  //使能TIM1在CCR1上的预装载寄存器
		TIM_OC3PreloadConfig(TIM1, TIM_OCPreload_Enable);  //使能TIM1在CCR1上的预装载寄存器
		
		TIM_ARRPreloadConfig(TIM1,ENABLE);
		
		NVIC_InitStruct.NVIC_IRQChannel = TIM1_UP_TIM10_IRQn;	  
		NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority = 0;
		NVIC_InitStruct.NVIC_IRQChannelSubPriority = 0;
		NVIC_InitStruct.NVIC_IRQChannelCmd = ENABLE;
		NVIC_Init(&NVIC_InitStruct);
		
		
		TIM_ITConfig(TIM1,TIM_IT_Update,ENABLE);
		TIM_Cmd(TIM1, ENABLE);  //使能TIM1
		
		TIM_CtrlPWMOutputs(TIM1,ENABLE);  
		TIM_ClearITPendingBit(TIM1, TIM_IT_Update);  //清除TIM2更新中断标志			
} 



double spwmVariation3(int k, int Carrier_frequency, double Modulation)
{
	
	double y;

	y = Modulation * (cos(2.0 * 3.1415926 * k / Carrier_frequency) - cos(2.0 * 3.1415926 * (k + 1) / Carrier_frequency));

	y += (2.0 * 3.1415926) / Carrier_frequency;

	y *= Carrier_frequency / (4.0 * 3.1415926);

	y = y * 2.0 - 1.0;
	
	if(y < 0)
        return (1.0 + y);
    else
        return y;
}



void Get_Wave()
{
	u32 i;
	for(i=0;i<Wave_len;i++)
	{
		Wave_data[i]=(u16)(4200*spwmVariation3(i, Wave_len,1.0));//arr是4200
			
	}
}


//void Change_Fre(u16 fre)
//{
//	
//		TIM_Cmd(TIM1, DISABLE); 
//		
//		Wave_len=(u16)(Wave_Max_len/fre);//  频率/目标频率 = 打一个周期需要的点数
//	
//		Get_Wave();
//	
//		TIM_Cmd(TIM1, ENABLE); 
//	
//}





