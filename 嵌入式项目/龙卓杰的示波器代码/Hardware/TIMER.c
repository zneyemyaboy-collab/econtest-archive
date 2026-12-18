#include "stm32f10x.h"
#include "Delay.h"
#include "lcd.h"

void TIM2_PWM_Init(u16 arr,u16 psc,u16 x)
{  
	GPIO_InitTypeDef GPIO_InitStructure;
	TIM_TimeBaseInitTypeDef  TIM_TimeBaseStructure;
	TIM_OCInitTypeDef  TIM_OCInitStructure;//配置定时器的输出比较功能
	
	//开启tim2，GPIO，AFIO的时钟
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);	//使能定时器2时钟
 	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA  | RCC_APB2Periph_AFIO, ENABLE);  //使能GPIO外设和AFIO复用功能模块时钟
 
   //初始化TIM3	不分频向上计数
	TIM_TimeBaseStructure.TIM_Period = arr; //设置在下一个更新事件装入活动的自动重装载寄存器周期的值
	TIM_TimeBaseStructure.TIM_Prescaler =psc; //设置用来作为TIMx时钟频率除数的预分频值 
	TIM_TimeBaseStructure.TIM_ClockDivision = 0; //设置时钟分割:TDTS = Tck_tim
	TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;  //TIM向上计数模式
	TIM_TimeBaseInit(TIM2, &TIM_TimeBaseStructure); //根据TIM_TimeBaseInitStruct中指定的参数初始化TIMx的时间基数单位
	
	//初始化TIM2 Channel2 PWM模式	 
	TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1; //选择定时器2的通道2为PWM模式1，控制PWM的工作方式
 	TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable; //比较输出使能，tIM2的输出状态
	TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_Low; //输出极性:输出极性为低电频有效，意味着定时器计数值小于比较值时输出为高电频，大于时输出为低
	TIM_OCInitStructure.TIM_Pulse=x;//设置PWM的脉冲宽度，即可设置PWM的占空比
	TIM_OC2Init(TIM2, &TIM_OCInitStructure);  //根据T指定的参数初始化外设TIM2

	TIM_CtrlPWMOutputs(TIM2, ENABLE);//使能PWM输出
	
	TIM_Cmd(TIM2, ENABLE);  //使能TIM2
}





void TIM1_Init()
{
	//配置时钟
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3,ENABLE);//使用APB1开启时钟函数，因为TIM2是APB1总线的外设,这里使用的是内部时钟，不需要初始化GPIO口
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA,ENABLE);
	
	//配置输入PWM的GPIO
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode=GPIO_Mode_IPU;//复用推挽输出把引脚的控制权由寄存器交给片上外设
	GPIO_InitStructure.GPIO_Pin=GPIO_Pin_6;
	GPIO_InitStructure.GPIO_Speed=GPIO_Speed_50MHz;
	GPIO_Init(GPIOA,&GPIO_InitStructure);
	//选择时基单元的时钟
	TIM_InternalClockConfig(TIM3);
	//配置时基单元
	TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure;
	TIM_TimeBaseInitStructure.TIM_ClockDivision=TIM_CKD_DIV1;//时钟分频
	TIM_TimeBaseInitStructure.TIM_CounterMode=TIM_CounterMode_Up;//计数器模式，向上计数
	TIM_TimeBaseInitStructure.TIM_Period=65536-1;//ARR，要实现调节不同的频率可以改变ARR和PSC但是改变ARR的话也会改变占空比，所以这里只调节PSC，当ARR的值为100时CCR的值直接就是占空比
	TIM_TimeBaseInitStructure.TIM_Prescaler=72-1;//7200-1;//预分频器的值、PSC
	TIM_TimeBaseInitStructure.TIM_RepetitionCounter=0;//重复计数器的值，高级计数器才用
	TIM_TimeBaseInit(TIM3,&TIM_TimeBaseInitStructure);//初始化时基单元
	
	//配置输入捕获的通道
	TIM_ICInitTypeDef TIM_ICInitStructure;
	TIM_ICInitStructure.TIM_Channel=TIM_Channel_1;//通道1
	TIM_ICInitStructure.TIM_ICFilter=0xF;//滤波
	TIM_ICInitStructure.TIM_ICPolarity=TIM_ICPolarity_Rising;//上升沿
	TIM_ICInitStructure.TIM_ICPrescaler=TIM_ICPSC_DIV1;//分频
	TIM_ICInitStructure.TIM_ICSelection=TIM_ICSelection_DirectTI;//不用缓冲寄存器
	TIM_ICInit(TIM3,&TIM_ICInitStructure);
 

	TIM_PWMIConfig(TIM3,&TIM_ICInitStructure);//效果等同于配置上面的两个通道，这个函数自动把另一个配置成相反的参数
	
	//配置主从模式
	TIM_SelectInputTrigger(TIM3,TIM_TS_TI1FP1);//配置触发源
	TIM_SelectSlaveMode(TIM3,TIM_SlaveMode_Reset);//配置从模式
	
	TIM_Cmd(TIM3,ENABLE);//启动定时器,启动之后cnt就会在内部时钟驱动下不断自增，当从模式信号来时清零
	
	delay_ms(50);
}

//获取占空比函数，高电平计数值在CCR2中整个周期计数值在CCR1中
uint8_t IC_GetDuty(void)
{//两个通道同时捕获，上升沿到下降沿为高电平时间，上升沿到上升沿为一个周期时间
//	LCD_ShowNum(740,115,TIM_GetCapture2(TIM3),6,16);
	return (TIM_GetCapture2(TIM3)+1)*100/(TIM_GetCapture1(TIM3)+1);//显示整数
	
}