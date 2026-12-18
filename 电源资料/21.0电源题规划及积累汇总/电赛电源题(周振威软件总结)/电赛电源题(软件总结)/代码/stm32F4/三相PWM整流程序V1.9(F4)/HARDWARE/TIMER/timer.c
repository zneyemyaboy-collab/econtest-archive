#include "timer.h"
#include "adc.h"
#include "usart.h"
#include "delay.h"
#include "dac.h"
#include "pid.h"
#include "oled.h"	
#include "PLL.h"
#include "sd.h" 

double SinTab[400];        //储存生成的正弦波表

u16 Count;      //相位
u16 Phase_Shiftr = 366;
int	Count_Sin_A=0, Count_Sin_B=0, Count_Sin_C=0;
int Count_Cos_A = 0, Count_Cos_B = 0, Count_Cos_C = 0;
float Active_Current_Target = 10, Idle_Current_Target = 0; //有功电流、无功电流目标值
float ACDC_Target = 55,Last_ACDC_Target = 50;               //ACDC目标电压值
extern float PF,PF_Target;                                  //功率因数,功率因数目标值
extern float ACDC_Voltage,DCDC_Voltage,DCDC_Current;        //ACDC、DCDC输出电压、DCDC输出电流
extern float DC_V,DC_I;           //DCDC目标电压、电流值
extern float AC_V ,AC_I;          //ACDC输入电压、电流值
  


void SineWave_Data(u16 cycle, double* D, float Um)
{
	uint16_t i;
	for (i = 0; i < cycle; i++)
	{
		D[i] = (double)(Um * arm_sin_f32((1.0 * i / (cycle - 1)) * 2 * PI));   //正弦离散化公式
	}
}



void TIM2_NVIC_Init(u32 arr, u32 psc)
{
	TIM_TimeBaseInitTypeDef  TIM_TimeBaseStructure;
	NVIC_InitTypeDef NVIC_InitStructure;

	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);  	//TIM2时钟使能

	//时基结构体初始化
	TIM_TimeBaseStructure.TIM_Prescaler = psc;  //定时器分频
	TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up; //向上计数模式
	TIM_TimeBaseStructure.TIM_Period = arr;   //自动重装载值
	TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
	TIM_TimeBaseStructure.TIM_RepetitionCounter = 0;// 重复计数器的值，没用到不用管
	TIM_TimeBaseInit(TIM2, &TIM_TimeBaseStructure);//初始化定时器2

	NVIC_InitStructure.NVIC_IRQChannel = TIM2_IRQn;   //TIM2中断TIM2_IRQn
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0x00;           //主优先级0级
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0x02;           //从优先级0级
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;      //IRQ通道被使能
	NVIC_Init(&NVIC_InitStructure);                                     //根据NVIC_InitStruct中指定的参数初始化外设NVIC寄存器

	TIM_ClearFlag(TIM2, TIM_IT_Update);   //必须先清除配置时候产生的更新标志
	TIM_ITConfig(TIM2, TIM_IT_Update, ENABLE);//使能指定的TIM1中断,允许更新中断（计数器溢出或软件初始化时）
	TIM_Cmd(TIM2, ENABLE); //使能 TIM2 外设
}


//定时器1中断服务程序
void TIM1_UP_TIM10_IRQHandler(void)
{
	if (TIM_GetITStatus(TIM1, TIM_IT_Update) == SET) //溢出中断
	{
		Voltage_to_read(&stAcInputVolt, ADC_Filter(PLL_A) - 2423, ADC_Filter(PLL_B) - 2476, ADC_Filter(PLL_C) - 2444);       //读取ACDC输入电压值
		Voltage_to_read(&Incoming_Current, ADC_Filter(IA) - 2418, ADC_Filter(IB) - 2499, ADC_Filter(IC) - 2479);             //读取ACDC输入电流值
		ACDC_Voltage = 0.015793049693907f * Second_order_filter(&AC_DC_V, ADC_Filter(ACDC_V)) + 0.288980235288582f;          //读取ACDC输出电压值
		Count = PLL(Three_Phase);
		Count_Sin_A = (Count + Phase_Shiftr + 000) % 400;
		Count_Sin_B = (Count + Phase_Shiftr + 266) % 400;
		Count_Sin_C = (Count + Phase_Shiftr + 133) % 400;
		Count_Cos_A = (Count + Phase_Shiftr + 100) % 400;
		Count_Cos_B = (Count + Phase_Shiftr + 366) % 400;
		Count_Cos_C = (Count + Phase_Shiftr + 233) % 400;
		Uabc_dq.Sinwt = SinTab[Count_Sin_A];
		Uabc_dq.Sinwt_Lagging = SinTab[Count_Sin_B];
		Uabc_dq.Sinwt_Leading = SinTab[Count_Sin_C];
		Uabc_dq.Coswt = SinTab[Count_Cos_A];
		Uabc_dq.Coswt_Lagging = SinTab[Count_Cos_B];
		Uabc_dq.Coswt_Leading = SinTab[Count_Cos_C];
		Uabc_to_dq(&Incoming_Current, &Uabc_dq);  //dq变换
		if (Count == 200)
		{
			static float ac_v;
			arm_sqrt_f32(stClark.Ualpha * stClark.Ualpha + stClark.Ubete * stClark.Ubete, &ac_v);
			Last_ACDC_Target = ACDC_Target;
			AC_V = 0.027246957303675f * ac_v + 0.6495997409336672f;
			ACDC_Target = 1.75 * 0.1 * AC_V + 0.9 * Last_ACDC_Target;
			if (ACDC_Target < 38)   ACDC_Target = 38;
			arm_sqrt_f32(Uabc_dq.Ud * Uabc_dq.Ud + Uabc_dq.Uq * Uabc_dq.Uq, &AC_I);
			PF = Uabc_dq.Ud / AC_I;
		}
		Uabc_dq.Ud = Incremental_PID(&PID_DCAC_Id, Uabc_dq.Ud, Active_Current_Target);
		Uabc_dq.Uq = Incremental_PID(&PID_DCAC_Iq, Uabc_dq.Uq, Idle_Current_Target);
		dq_to_Uabc(&Uabc_dq, &dq_Uabc);
		TIM1->CCR1 = (dq_Uabc.Ua + 2099);
		TIM1->CCR2 = (dq_Uabc.Ub + 2099);
		TIM1->CCR3 = (dq_Uabc.Uc + 2099);

	}
	TIM_ClearFlag(TIM1, TIM_IT_Update);/*清中断标志*/

}


//定时器2中断服务程序
void TIM2_IRQHandler(void)
{
	if (TIM_GetITStatus(TIM2, TIM_IT_Update) == SET)              //检查TIM2更新中断发生与否
	{
		static float idle_work;
		Active_Current_Target = Incremental_PID(&PID_ACDC_V, ACDC_Voltage, ACDC_Target);   //计算ACDC输入有功电流目标值                             
		arm_sqrt_f32((1 - PF_Target * PF_Target) * Active_Current_Target * Active_Current_Target, &idle_work);
		Idle_Current_Target = idle_work / PF_Target;  //计算ACDC输入无功电流目标值
	}
	TIM_ClearITPendingBit(TIM2, TIM_IT_Update);  //清除TIM1更新中断标志
}




//定时器8中断服务程序
void TIM8_UP_TIM13_IRQHandler(void)
{
	if (TIM_GetITStatus(TIM8, TIM_IT_Update) == SET) //溢出中断
	{
		DCDC_Voltage = 0.011160050596711f * Second_order_filter(&DC_DC_V, ADC_Filter(DCDC_V)) - 0.134334730242561f;
		DCDC_Current = 0.002913886783341f * Second_order_filter(&DC_DC_I, ADC_Filter(DCDC_I)) - 6.538898056319169f;
		TIM8->CCR1 = Incremental_PID(&PID_DCDC_V, DCDC_Voltage, DC_V);
		//TIM8->CCR1 = Incremental_PID(&PID_DCDC_I,DCDC_Current,DC_I);
	}
	TIM_ClearFlag(TIM8, TIM_IT_Update);/*清中断标志*/

}

