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
void Menu_ACAC(void);
void Menu_DCAC(void);
void Menu_DCDC(void);
/*******************宏定义区******************/
#define k  0.42
/*******************变量定义区****************/
float Add_theta=value_2pi/400;
float theta=0;
float32_t cos_vol;
float duty1=0.7;                           //占空比控制
PID_TypeDef ACAC;
float Vo_target=15;						
/*DCAC参数*/
float Io,Uo,Uog,Ui,Ii,Io_rms;  
float Uo_rms,Ui_rms;                          //电压有效值
float Uref = 3.3f / 4095.0f; 
float duty=0.7;                            //调制深度
u16 Key_val,Menu=1,L_mode=0,mode=0; //按键参数
u16 DCDC_State=0,DCAC_State=0;
u8 ACAC_State=0;
u8 out=0;

/*可操纵量*/
float Uo_ture=24.0f+k;
float Uo_face=24.0f;
/*******************主函数区******************/
int main()
{
	Init_All();
	Dac_Init();
	ADC123_Init();
	duty1_PID_init(&ACAC);
	while(1)
	{
		OLED_ShowMenu();
		OLED_Update();
	}
}

/*******************中断区*********************/

/*
24       23.872
24.5     24.617
25       25.059
25.5     25.694
26       26.325
26.5     26.951
27       27.591
27.5     28.215
28       28.830
28.5     29.455
29       30.080
29.5     30.684
30       31.292
30.5     31.915
31       32.518
31.5     33.123
32       33.727
32.5     34.330
33       34.925
33.5     35.536
34       36.135
34.5     36.723
35       37.321
35.5     37.922
36       38.502
*/
void TIM3_IRQHandler()
{
	if(TIM_GetITStatus(TIM3,TIM_IT_Update)!=RESET)
	{
		theta+=Add_theta;	
		if(theta>=value_2pi) theta=0;
		cos_vol = arm_cos_f32(theta);		
		
//		Uo=(ADC_GetConversionValue(ADC1)*Uref-1.65)*50.0161;
//		Uo_rms=cac_rms(Uo);
//		
//		ACAC.current_value=Uo_rms;//当前值
//		ACAC.initial_value=Uo_ture;//目标值
//		duty+=PID_count(&ACAC);
		
		if(Menu == 1 || Menu == 3)
		{
			PWM5_Out(0.7f);
			PWM6_Out(0.7f);
		}
		if(Menu == 2)
		{
			PWM1_Out(0.5f + 0.5f * 0.7f * cos_vol);
			PWM2_Out(0.5f - 0.5f * 0.7f * cos_vol);
		}

		TIM_ClearITPendingBit(TIM3,TIM_IT_Update);
	}
}

/****************自定义函数区*****************/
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
	Key_val=KEY_Scan(0);
		
		if(Key_val==KEY2_PRES)
		{
			OLED_Printf(80,OLED_MenuLine2+(Menu-1)*9,OLED_6X8," ");
			Menu--;
			if(Menu<1)
			{
				Menu=1;
			}
		}
		else if(Key_val==KEY5_PRES)
		{
			OLED_Printf(80,OLED_MenuLine2+(Menu-1)*9,OLED_6X8," ");
			Menu++;
			if(Menu>3)
			{
				Menu=3;
			}	
		}
		if(Key_val==KEY1_PRES)
		{
			if(Menu==1)//模式1
			{
				TIM_Cmd(TIM8,ENABLE);
				Menu_ACAC();
			}
			if(Menu==2)//模式2
			{
				TIM_Cmd(TIM1,ENABLE);
				Menu_DCAC();
			}
			if(Menu==3)//模式3
			{
				TIM_Cmd(TIM8,ENABLE);
				Menu_DCDC();
			}
		}
		OLED_Printf(1,14,OLED_6X8,"----------------------");
		OLED_Printf(45,1,OLED_8X16,"Menu");
		OLED_Printf(45,OLED_MenuLine2,OLED_6X8,"AC-AC");
		OLED_Printf(45,OLED_MenuLine3,OLED_6X8,"DC-AC");
		OLED_Printf(45,OLED_MenuLine4,OLED_6X8,"DC-DC");
		OLED_Printf(80,OLED_MenuLine2+(Menu-1)*9,OLED_6X8,"<");
		OLED_Update();
}


void Menu_ACAC(void)
{
	u8 i=0;
	while(1)
	{
		OLED_Clear();
		OLED_Printf(1,14,OLED_6X8,"----------------------");
			OLED_Printf(25,1,OLED_8X16,"ACAC-Mode");
							OLED_Printf(25,30,OLED_8X16,"Working...");
//		OLED_Printf(1,OLED_MenuLine1,OLED_6X8,"Duty:%.2f",duty);
//		OLED_Printf(1,OLED_MenuLine2,OLED_6X8,"Uo_true:%.2f",Uo_ture);
//		OLED_Printf(1,OLED_MenuLine3,OLED_6X8,"Uo_face:%.2f",Uo_face);
//		OLED_Printf(1,OLED_MenuLine4,OLED_6X8,"Uo_rms:%.2f",Uo_rms);
		
		
		Key_val=KEY_Scan(0);
		if(Key_val==KEY1_PRES)
		{
			TIM_Cmd(TIM8,DISABLE);
			for(i=0;i<4;i++)
			{
				OLED_Printf(25,1,OLED_8X16,"Shut Down ");
				delay_ms(50);
				OLED_Update();
				OLED_Printf(25,1,OLED_8X16,"          ");
				delay_ms(50);
				OLED_Update();
			}
			OLED_Clear();
			break;
		}
		if(Key_val==KEY2_PRES)
		{
			Uo_face+=0.5;
			Uo_ture+=k;
		}
		if(Key_val==KEY5_PRES)
		{
			Uo_face-=0.5;
			Uo_ture-=k;
		}
/*************************步进电压限幅********************/		
//		if(Uo_ture>36+60*k){Uo_ture=36+k;}
//		else if(Uo_ture<24+k){Uo_ture=24+k;}
/************************步进占空比限幅*******************/
		if(duty<0.35){duty=0.35;}
		else if(duty>0.9){duty=0.9;}
		OLED_Update();
	}
}

void Menu_DCAC(void)
{
	u8 i=0;
	while(1)
	{
		OLED_Clear();
		OLED_Printf(1,14,OLED_6X8,"----------------------");
			OLED_Printf(25,1,OLED_8X16,"DCAC-Mode");
					OLED_Printf(25,30,OLED_8X16,"Working...");

		
		Key_val=KEY_Scan(0);
		if(Key_val==KEY1_PRES)
		{
			TIM_Cmd(TIM1,DISABLE);
			for(i=0;i<4;i++)
			{
				OLED_Printf(25,1,OLED_8X16,"Shut Down ");
				delay_ms(50);
				OLED_Update();
				OLED_Printf(25,1,OLED_8X16,"          ");
				delay_ms(50);
				OLED_Update();
			}
			OLED_Clear();
			break;
		}
		OLED_Update();		
	}
}
void Menu_DCDC(void)
{
	u8 i=0;
	while(1)
	{
		OLED_Clear();
		OLED_Printf(1,14,OLED_6X8,"----------------------");
			OLED_Printf(25,1,OLED_8X16,"DCDC-Mode");	
					OLED_Printf(25,30,OLED_8X16,"Working...");
		
		Key_val=KEY_Scan(0);
		if(Key_val==KEY1_PRES)
		{
			TIM_Cmd(TIM8,DISABLE);
			for(i=0;i<4;i++)
			{
				OLED_Printf(25,1,OLED_8X16,"Shut Down ");
				delay_ms(50);
				OLED_Update();
				OLED_Printf(25,1,OLED_8X16,"          ");
				delay_ms(50);
				OLED_Update();
			}
			OLED_Clear();
			break;
		}
		OLED_Update();
	}
}