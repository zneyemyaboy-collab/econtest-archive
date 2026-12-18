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

u8 Keynum,menu=0;
u8 flag_acac=0,acac_mode=0;


float32_t uref = 3.3f / 4095.0f; 
SOGI_PLL_DATA_DEF SOGI_U;
float32_t cos_vol;

float duty1=0.5;                       //占空比控制
float Vo_target=30;
PID_TypeDef AC_AC;

/*ACAC参数*/
uint16_t Io1,Io2,Vo,Vog;  
float32_t Io1_rms,Io2_rms,Vo_rms;
float k=1;
#define value_2pi 2.0f * 3.141592653589


/*自定义函数区域*/ 
void Master_Slave_PWM_Init(void);
float cac_rms(float x);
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
	Dac_Init();
	
	
		TIM6_Configuration();//中断
	TIM1_PWM_Init(8400-1,1-1);//向上对齐

		
	LED0=0;
	
duty1_PID_init(&AC_AC);
	while(1)
	{
				Keynum=KEY_Scan(0);
			

				if(menu==0)//开关界面
				{
					
						if(Keynum==KEY5_PRES)//开
						{
							LED0=1;
							flag_acac=1;
							TIM_CtrlPWMOutputs(TIM1, ENABLE);
						}
					if(Keynum==KEY3_PRES)//关
						{
							LED0=0;
							flag_acac=0;
							TIM_CtrlPWMOutputs(TIM1, DISABLE);						
						}			
				}
				
			if(flag_acac==1)
						OLED_Printf(0,0,OLED_6X8,"open  ");	
			else
						OLED_Printf(0,0,OLED_6X8,"close ");	
		
		
			OLED_Printf(0,50,OLED_6X8,"duty1:%.2f ",duty1);
			OLED_Printf(0,20,OLED_6X8,"Vo:%.2f ",Vo_rms);
//			OLED_Printf(60,30,OLED_6X8,"Io1:%.3f",Io1_rms);	
//			OLED_Printf(60,40.0,OLED_6X8,"Io2:%.3f",Io2_rms);	
			OLED_Update();
				
	}
}



/*************************************中断函数************************************/
void TIM6_DAC_IRQHandler(void)
{
	static u16 count=0;
	float c;
    if (TIM_GetITStatus(TIM6, TIM_IT_Update) != RESET)
    {

        Vo  = ADC_GetConversionValue(ADC3); 
	//			Vo_rms = cac_rms((Vo * uref - 1.65) *  40.1515);
			Vo_rms = cac_rms((Vo * uref - 1.574) *  28.53653);
			
		if(count>=399)
			{
				if(flag_acac==1)//单独作用电压环
						{
							AC_AC.initial_value = Vo_target;
							AC_AC.current_value = Vo_rms;
							duty1-=PID_count(&AC_AC);
						}
								count=0;
			}								
			count++;
				
			if(duty1>0.98)
				duty1=0.98;
			else if(duty1<0.5)
				duty1=0.5;
					
				//ACAC输出
				if(flag_acac==1)
				{
					PWM1_Out(duty1);
					PWM2_Out(duty1);	
					PWM3_Out(duty1);	
//					PWM1_Out(0.6);
//					PWM2_Out(0.6);	
//					PWM3_Out(0.6);					
				}				       
        TIM_ClearITPendingBit(TIM6, TIM_IT_Update); // 清除中断标志
    }
}
