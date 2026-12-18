#include "sys.h"
#include "delay.h"
#include "usart.h"
#include "led.h"
#include "pwm.h"
#include "OLED.h"
#include "beep.h"
#include "key.h"
#include "adc.h"
#include "spwm.h"
#include "DMA_PWM.h"
#include "User_ADC.h"
#include "Matrix_pwm.h"
#include "dac.h"
#include "timer.h"
#include "lcd.h"
#include "pid.h"
#include "pfc.h"
//按键菜单相关标志
//u8 Keynum,menu=0;
//开启关闭参数
//u8 flag_dcac=0,flag_pwm_on=0;

float32_t uref = 3.3f / 4095.0f; 
//锁相
SOGI_PLL_DATA_DEF SOGI_U;
float32_t cos_vol;

float duty1=0.7;                       //占空比控制
float Vo_target=24;
PID_TypeDef DC_AC;

/*DCAC参数*/
uint16_t Io,Vo,Vog;  
float32_t Vo_rms;

#define value_2pi 2.0f * 3.141592653589

float Add_theta=value_2pi/400;
float theta=0;
float my,my1;

int main(void)
{ 
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
	delay_init(168);  //初始化延时函数
	uart_init(115200);	
	
	ADC123_Init();
	LED_Init();				//初始化LED端口 
	BEEP_Init();      //初始化蜂鸣器端口
	KEY_Init();       //初始化与按键连接的硬件接口	
	OLED_Init();
//	Dac_Init();

		TIM6_Configuration();//中断
		TIM1_PWM_Init(8400-1,1-1);//向上对齐	
		sogi_pll_init(&SOGI_U,50*value_2pi,0.00005f);
		LED0=0;
//		duty1_PID_init(&DC_AC);
	while(1)
	{
				
				
	}
}
/*************************************中断函数************************************/
void TIM6_DAC_IRQHandler(void)
{
	static u16 count=0;//计数

    if (TIM_GetITStatus(TIM6, TIM_IT_Update) != RESET)
    {
			
		theta+=Add_theta;
		
		if(theta>=value_2pi) theta=0;
			
//		Vo  = ADC_GetConversionValue(ADC1); 
				cos_vol = arm_cos_f32(theta);

		Vog = (Vo * uref - 1.645)*  58.4552;
		Vo_rms = cac_rms(Vog);
//			锁相
//			spll_sogi_func(&SOGI_U, Vog);
//			
//			
//		DC_AC.initial_value = Vo_target;
//		DC_AC.current_value = Vo_rms;
//		duty1+=PID_count(&DC_AC);											
//							
		if(duty1>0.9)duty1=0.9;
		else if(duty1<0.1)duty1=0.1;	
				
		PWM1_Out(0.5+duty1*0.5*cos_vol);
		PWM2_Out(0.5-duty1*0.5*cos_vol); 
//		PWM1_2_Out(0.5+duty1*0.5*cos_vol,0.5-duty1*0.5*cos_vol);
		
		DAC_SetChannel2Data(DAC_Align_12b_R,2048+cos_vol*2000);//锁相检查：DAC输出电压数据
        TIM_ClearITPendingBit(TIM6, TIM_IT_Update); // 清除中断标志
    }
}