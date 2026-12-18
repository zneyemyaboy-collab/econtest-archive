/*************************************头文件************************************/
//系统头文件
#include "sys.h"
#include "usart.h"
#include "delay.h"
//算法头文件
#include "pfc.h"
#include "pi.h"
#include "Power.h"
#include "math.h"
#include "arm_math.h"
//外设头文件
#include "led.h"
#include "key.h"
#include "DAC.h"
#include "ADC.h"
#include "spwm.h"
#include "OLED.h"

/************************************变量定义***********************************/
POWER_ANALYZER AC_SIN;
PI_TypeDef voltage_pid;

float32_t uref= 3.3f / 4095.0f;

float32_t K_vo = 40.10*14.86/15;
float32_t K_io = 1.8181;

u8 Key_val=0;
u16 time_cnt=0;
u16 mid_arr=4200;
float32_t PWM_duty;

float32_t uout;
float32_t iout;
float32_t uin;
float32_t iin;
float32_t set_point_u=30.0f;

uint8_t mode=0;
/************************************函数定义***********************************/
void Init_ALL(void);           //初始化外设
void Init_data(void);          //初始化所有数据
void Menu_Show(void);          //屏幕显示
void Key_Control(void);        //按键控制
void OPEN(void);               //开启从机
void CLOSE(void);              //关闭从机
/*************************************主函数************************************/
int main(void)
{
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
    delay_init(168);    
    Init_ALL();
		Init_data();
	  OLED_Printf(1,1,"No SIGN  ");
    while (1)
    {
        if (USART_RX_STA & 0x8000)     // 接收完成标志位
				{
					if(strcmp(USART_RX_BUF,"OPEN")==0) 
					{
						 OLED_Printf(1,1,"%s    ",USART_RX_BUF);
						 TIM1->CCR1=0;
						 TIM1->CCR2=0;
						 CtrlPWM1Outputs(1);
					}
					if(strcmp(USART_RX_BUF,"CLOSE")==0) 
					{
						 OLED_Printf(1,1,"%s",USART_RX_BUF);
						 CtrlPWM1Outputs(0);
					
					}
				}
			  Key_Control();
			  Menu_Show();
			  delay_ms(20);
	  }
}
/*************************************其他函数************************************/
//外设初始化
void Init_ALL()
{
    KEY_Init();                           //初始化按键
    OLED_Init();	                        //初始化OLED屏幕
	  TIM1_SPWM_Init(8399,0);               //初始化定时器1
    Adc_Init();                           //初始化ADC
	  uart_init(115200);                    //初始化蓝牙
}
//数据初始化
void Init_data()
{
		PI_clc(&voltage_pid);
	  PI_Init(&voltage_pid,0.0005f,0.01f,0.99f,0.01f);
    POWER_ANALYZER_reset(&AC_SIN);      
	  POWER_ANALYZER_config(&AC_SIN,20000,0,110,20); 
	  voltage_pid.Output=0.8;
    time_cnt=0;
}
//按键控制
void Key_Control()
{
		Key_val=KEY_Scan(0);
	  if(Key_val==1) {CtrlPWM1Outputs(1); OLED_Printf(4,1,"*");}
    if(Key_val==2) {CtrlPWM1Outputs(0); OLED_Printf(4,1," ");}
	  if(Key_val==3) set_point_u+=0.5;
    if(Key_val==4) set_point_u-=0.5; 
}
//屏幕显示
void Menu_Show(void)
{
	  OLED_Printf(2,1,"IRms:%.2f   ",AC_SIN.iRms);
    OLED_Printf(3,1,"URms:%.2f   ",AC_SIN.vRms);
    OLED_Printf(4,2,"set_u:%.2f   ",set_point_u);
}

/************************************中断函数***********************************/
void TIM1_UP_TIM10_IRQHandler()
{
    if (TIM_GetITStatus(TIM1, TIM_IT_Update) != RESET)
    {
			 uout= (ADC_Value(0)*uref-1.65)*K_vo;
			 iout= (ADC_Value(1)*uref-1.65)*K_io;
       AC_SIN.i=iout;
       AC_SIN.v=uout;
	     POWER_ANALYZER_run(&AC_SIN);
			 if(time_cnt<400-1)
       time_cnt++;
			 else
			 {
				 time_cnt=0;
				 PWM_duty=IncPIDCal(&voltage_pid,AC_SIN.vRms, set_point_u) ;
			 }
			 TIM1->CCR1=PWM_duty*mid_arr*2;
			 TIM1->CCR2=PWM_duty*mid_arr*2;
			 TIM_ClearITPendingBit(TIM1, TIM_IT_Update);
    }
}