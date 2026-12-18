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
POWER_ANALYZER AC_SINI1;
POWER_ANALYZER AC_SINI2;
float32_t uref = 3.3f / 4095.0f; 
SOGI_PLL_DATA_DEF SOGI_U;
float32_t cos_vol;

float duty1=0.70;                       //占空比控制
float Vo_target=30;
PID_TypeDef AC_AC;
PID_TypeDef AC_AC_I;
/*ACAC参数*/
uint16_t Io1,Io2,Vo;  
float Io1_rms,Io2_rms,Vo_rms,Vi_rms,Vi,Vig,Vog;
float Io1_s,Io2_s;
float k=1;
float Io1_av[5],Io2_av[5];

#define value_2pi 2.0f * 3.141592653589
QPRController Uo_wave;

PID_TypeDef_1 I_pid;

/*自定义函数区域*/ 
void Master_Slave_PWM_Init(void);
float cac_rms(float x);
void C10_off();
void C10_on();
void change_Init();

int main(void)
{ 
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
	delay_init(168);  //初始化延时函数
	uart_init(115200);	
	
//	delay_ms(1000);
	
	ADC123_Init();
	change_Init();
	LED_Init();				//初始化LED端口 
	BEEP_Init();      //初始化蜂鸣器端口
	KEY_Init();       //初始化与按键连接的硬件接口	
	OLED_Init();
	Dac_Init();
	
	
	TIM6_Configuration();//中断
	TIM1_PWM_Init(8400-1,1-1);//向上对齐
		
//	TIM4_PWM_Init(2100-1,1-1);//这个是中央对齐	

	acacI_PID_init(&AC_AC_I);
	duty1_PID_init(&AC_AC);

LED0=0;

		PID_1_clc(&I_pid);
	  PID_1_Init(&I_pid,0.01f,0.001f,0.000000,0.95f,0.5f);
	while(1)
	{
		
		Keynum=KEY_Scan(0);
			
		if(Keynum==KEY1_PRES)
		{			
			
				 menu++;
				 menu%=4;
		}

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
				C10_off();
				LED0=0;
				flag_acac=0;
				TIM_CtrlPWMOutputs(TIM1, DISABLE);						
			}			
		}		
		if(menu==1)//开关界面
		{
			if(Keynum==KEY5_PRES)//开启动并联
			{
						acac_mode = 1;
			}
			if(Keynum==KEY3_PRES)//关
			{
					acac_mode = 0;
			}			
		}	
		if(menu==2)//调整电流比值k
		{
			if(k>=3)
			{k=3;}
			if(k<=0.3)
			{k=0.3;}
			if(Keynum==KEY2_PRES)
			{
				k+=0.1;
			}
			if(Keynum==KEY3_PRES)
			{
				k-=0.01;
			}
			if(Keynum==KEY4_PRES)
			{
				k+=0.01;
			}		
			if(Keynum==KEY5_PRES)
			{
				k-=0.1;
			}	
			
		}
		if(menu==3)//调整电流比值k
		{
			if(Vo_target>=40.4)
			{Vo_target=40;}
			if(Vo_target<=24.4)
			{Vo_target=24;}
				if(Keynum==KEY2_PRES)
				{
					Vo_target+=0.5;
				}
//						if(Keynum==KEY3_PRES)
//						{
//							Vo_target-=1;
//						}
//						if(Keynum==KEY4_PRES)
//						{
//							Vo_target+=1;
//						}		
				if(Keynum==KEY5_PRES)
				{
					Vo_target-=0.5;
				}	
			
		}
		
				
			if(flag_acac==1)
						OLED_Printf(0,0,OLED_6X8,"open  ");	
			else
						OLED_Printf(0,0,OLED_6X8,"close ");	
		
			//第一列的显示
						OLED_Printf(0,10,OLED_6X8,"menu:%d",menu);
			
				
			//第二列显示
				OLED_Printf(60,0,OLED_6X8,"flag_acac:%d ",flag_acac);	
				OLED_Printf(60,10,OLED_6X8,"acac_mode:%d ",acac_mode);	
			OLED_Printf(60,20,OLED_6X8,"Vo_tar:%.1f",Vo_target);
				OLED_Printf(60,30,OLED_6X8,"k:%.2f",k);					
			
			OLED_Printf(0,50,OLED_6X8,"duty1:%.5f ",duty1);
			OLED_Printf(0,20,OLED_6X8,"Vo:%.2f ",Vo_rms);
			OLED_Printf(0,30,OLED_6X8,"Io1:%.2f",Io1_rms);	
			OLED_Printf(0,40.0,OLED_6X8,"Io2:%.2f",Io2_rms);
			OLED_Printf(60,40.0,OLED_6X8,":%.2f",Io1_rms/Io2_rms);
			OLED_Update();
			}
}




/*************************************中断函数************************************/
void TIM6_DAC_IRQHandler(void)
{
	static u16 count=0,cnt=0;
	float c;
    if (TIM_GetITStatus(TIM6, TIM_IT_Update) != RESET)
    {
			  Io1 = ADC_GetConversionValue(ADC1);
        Io2  = ADC_GetConversionValue(ADC2);
				Vo  = ADC_GetConversionValue(ADC3); 
	
				Vo_rms = cac_rms((Vo * uref - 1.65) *  40.4015);		
				Io1_rms = cac_rms_Io1((Io1 * uref - 1.668) *7.326718);
				Io2_rms = cac_rms_Io((Io2 * uref - 1.642) * 4.90646);
				
			
			if(acac_mode==0)
			{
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
			}
			else if(acac_mode==1)
			{
				if(cnt>=9)
				{
					if(flag_acac==1)//并联作用电流环
					{
//								AC_AC_I.initial_value =  Io1_rms/(k) ;// Io1/Io2=k
//									AC_AC_I.initial_value = Io1_rms / (0.932f * k + 0.080f); // 统一公式: 分母 = 0.932k + 0.080
						AC_AC_I.initial_value = Io1_rms / (0.950f * k + 0.007f); // 统一公式: 分母 = 0.950k + 0.007
						AC_AC_I.current_value = Io2_rms;
						duty1+=PID_count(&AC_AC_I);
					}
				cnt=0;			
				}	
				cnt++;
			}


			
			if(duty1>0.98)			
				duty1=0.98;
			else if(duty1<0.45)
				duty1=0.45;		

				//ACAC输出
				if(flag_acac==1)
				{
					PWM1_Out(duty1);
					PWM2_Out(duty1);
					PWM3_Out(duty1);
				}
				
        TIM_ClearITPendingBit(TIM6, TIM_IT_Update); // 清除中断标志
    }
}

void change_Init()
{
	GPIO_InitTypeDef  GPIO_InitStructure;
  RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC, ENABLE); // 使能GPIOF时钟

  // GPIOC10, C11, C12 初始化设置
  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10 ;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;      // 普通输出模式
  GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;     // 推挽输出
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz; // 100MHz
  GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_DOWN;      // XIA拉
  GPIO_Init(GPIOC, &GPIO_InitStructure);            // 初始化
	
	GPIO_ResetBits(GPIOC, GPIO_Pin_10);
//  GPIO_SetBits(GPIOC, GPIO_Pin_10); // GPIOF9, F10设置高，灯灭
}

void C10_on()
{
	GPIO_SetBits(GPIOC, GPIO_Pin_10); // GPIOF9, F10设置高，灯灭
}
void C10_off()
{
	GPIO_ResetBits(GPIOC, GPIO_Pin_10);
}