/*******************单相逆变******************/
#include "stm32f4xx.h"                  
#include "delay.h"
#include "usart.h"
#include "spwm.h"
#include "lcd.h"
#include "pid.h"
#include "dac.h"
#include "adc.h"
#include "oled.h"
#include "pwm.h"
#include "key.h"
#include "timer.h"
#include "pfc.h"

/*******************函数定义区****************/
void Init_All(void);
void OLED_ShowMenu(void);

/*******************宏定义区******************/

/*******************变量定义区****************/
float Add_theta=value_2pi/400;
float theta=0;
float32_t cos_vol;
float duty1=0.7;                           //占空比控制
PID_TypeDef DC_AC;
float Vo_target=15;						
/*DCAC参数*/
float Io,Vo,Vog;  
float Vo_rms;                          //电压有效值
float uref = 3.3f / 4095.0f; 
float duty=0.7;                            //调制深度
u16 Key_val,Menu=0,L_mode=0,mode=0; //按键参数
u16 DCDC_State=0,DCAC_State=0;

/*******************主函数区******************/
int main()
{
	Init_All();
	Dac_Init();
	ADC123_Init();
	duty1_PID_init(&DC_AC);
	while(1)
	{
		Key_val=KEY_Scan(0);
		
		if(Key_val==KEY1_PRES)
		{
			Menu++;
			if(Menu==2)
			{
				Menu=0;
			}
		}
		if(Menu==0)//逆变模式控制界面
		{
			if(Key_val==KEY2_PRES)
			{
				DCAC_State=1;
				TIM_Cmd(TIM1,ENABLE);
			}
			if(Key_val==KEY5_PRES)
			{
				DCAC_State=0;
				TIM_Cmd(TIM1,DISABLE);
			}			
		}
		if(Menu==1)//斩控模式控制界面
		{
			if(Key_val==KEY2_PRES)
			{
				DCDC_State=1;
				TIM_Cmd(TIM8,ENABLE);
			}
			if(Key_val==KEY5_PRES)
			{
				DCDC_State=0;
				TIM_Cmd(TIM8,DISABLE);
			}			
		}
		OLED_ShowMenu();
		OLED_Update();
		
	}
}

 
void TIM3_IRQHandler()
{
	if(TIM_GetITStatus(TIM3,TIM_IT_Update)!=RESET)
	{

		Vo=ADC_GetConversionValue(ADC1); //瞬时电压
		Vog=ADC_GetConversionValue(ADC2);//母线电压
		Io=ADC_GetConversionValue(ADC3); //瞬时电流
		
		Io=(Io*uref-1.64)*2.4778*2;
		Vo=(Vo*uref-1.65)*39.65;
		Vog=(Vog*uref-1.65)*41.0147;
		Vo_rms=cac_rms(Vo);

		theta+=Add_theta;	
		if(theta>=value_2pi) theta=0;
		cos_vol = arm_cos_f32(theta);
		
		if(duty1>0.9)duty1=0.9;
		else if(duty1<0.1)duty1=0.1;
		
		DC_AC.initial_value = Vo_target;
		DC_AC.current_value = Vo_rms;
		duty1+=PID_count(&DC_AC);											
		
		PWM4_Out(duty);    
		PWM1_Out(0.5+duty1*0.5*cos_vol);
		PWM2_Out(0.5-duty1*0.5*cos_vol);
	
		TIM_ClearITPendingBit(TIM3,TIM_IT_Update);
	}
}
 
  void Init_All()
{
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
	delay_init(168);
	LCD_Init();
	uart_init(115200);
	OLED_Init();
	KEY_Init();
	TIM1_SPWM_Init(8400-1,1-1);//定时器1初始化
//	TIM1_PWM_Init(8400-1,1-1);
	TIM8_PWM_Init(8400-1,1-1);
	TIM3_Int_Init(4200-1,1-1);//中断定时器3初始化
}

void OLED_ShowMenu(void)
{
	OLED_Printf(1,1,OLED_6X8,"DC-DC:%d",DCDC_State);
	OLED_Printf(1,10,OLED_6X8,"DC-AC:%d",DCAC_State);
	OLED_Printf(50,1,OLED_6X8,"Menu:%d",Menu);
	OLED_Printf(1,19,OLED_6X8,"Vo_target:%.1f",Vo_target);
	OLED_Printf(1,28,OLED_6X8,"Io:%.2f",Io);
	OLED_Printf(1,37,OLED_6X8,"Vo:%.2f",Vo);
	OLED_Printf(1,46,OLED_6X8,"Vo_rms:%.2f",Vo_rms);
	OLED_Printf(1,55,OLED_6X8,"Vog:%.2f",Vog);

//	OLED_Printf(85,19,OLED_6X8,"V");
//	OLED_Printf(50,28,OLED_6X8,"A");
//	OLED_Printf(50,37,OLED_6X8,"V");
//	OLED_Printf(70,46,OLED_6X8,"V");
//	OLED_Printf(50,55,OLED_6X8,"V");

}



