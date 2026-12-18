/************************************************
STM32H743 裸机开发
          HAL库版本
作者：ZhouA  VERSION 1.0
************************************************/
/*************************************头文件************************************/
//系统头文件
#include "sys.h"
#include "usart.h"
#include "delay.h"
//算法头文件
#include "pfc.h"
#include "math.h"
#include "arm_math.h"	
//外设头文件
#include "MPU.h"
#include "led.h"
#include "key.h"
#include "lcd.h"
#include "lcd_init.h"
#include "DAC.h"
#include "adc.h"
//svpwm头文件
#include "timer.h"
#include "transformation.h"
#include "PI_controller.h"
#include "svpwm.h"
#include "IRQ_task.h"

/************************************变量定义***********************************/
uint8_t Key_val=0;
float vol=10.0;

/************************************函数定义***********************************/
void Init_ALL(void);                   //初始化外设
void Set_vol(u16 vol);
/*************************************主函数************************************/
int main(void)
{
    sys_cache_enable();                   // 打开L1-Cache  
    HAL_Init();                           // 初始化HAL库 
    sys_stm32_clock_init(160, 5, 2, 4);   // 设置时钟, 400Mhz 
    delay_init(400);                      // 延时初始化 
	  usart_init(1000000);                   // 串口初始化 
	  Init_ALL();                           // 初始化所有外设 
    while (1)
    {
			  LCD_ShowChinese(36,line1,"开环控制",BLACK,WHITE,16,0);
			  Key_val=key_scan(0);
			  if(Key_val==2)
				{
					 LCD_printf(20,line2,BLACK,WHITE,16,0,"%d  open  ",Key_val);
					 svpwm_on();
				}
				if(Key_val==5)
				{
					 LCD_printf(20,line2,BLACK,WHITE,16,0,"%d  close",Key_val);
					 svpwm_off();
				}
				if(Key_val==3)  vol+=0.1;
				if(Key_val==4)  vol-=0.1;
				if(Key_val==1)
				{
					 Set_vol(vol);
				}
				LCD_printf(20,line3,BLACK,WHITE,16,0,"%.2f",Ia);
				LCD_printf(20,line4,BLACK,WHITE,16,0,"%.2f   ",vol);
				LCD_printf(20,line5,BLACK,WHITE,16,0,"%.2f  ",Theta);
				if(Ia==0)LCD_printf(20,line6,BLACK,WHITE,16,0,"!!!!!"); 
			  LED1_TOGGLE(); //LED闪烁
        delay_ms(20);
				
    }
}
/*************************************其他函数************************************/
//外设初始化
void Init_ALL()
{
    led_init();                           // 初始化LED 
	  key_init();                           // 按键初始化
	  dac_init(1);                          // DAC初始化
	  dac_init(2);                          // DAC初始化
	  adc_init();                           // ADC初始化
	  sogi_pll_init(&PFC,50 * value_2pi, 0.0000625f);
	  LCD_Init();                           // 屏幕初始化
	  LCD_Fill(0,0,LCD_W,LCD_H,WHITE);      // 屏幕刷新          
	  SVPWM_Init();         // 100Mhz的计数频率 10Khz的周期 
	  svpwm_off();
	  INT_TIM2_Config();
	  LCD_printf(20,line2,BLACK,WHITE,16,0,"%d  close",Key_val);
}

void Set_vol(u16 vol)
{
	  if(vol>9)
		{
			 printf("vo\r\n");
			 delay_ms(1);
			 printf("l:\r\n");
			 delay_ms(1);
			 printf("%d\r\n",vol);
			 delay_ms(1);
			 printf("\r\n");
		}
		else if(vol>0&&vol<10)
		{
			 printf("vo\r\n");
			 delay_ms(1);
			 printf("l:\r\n");
			 delay_ms(1);
			 printf("%d:\r\n",vol);
			 delay_ms(1);
			 printf("\r\n");
		}
}