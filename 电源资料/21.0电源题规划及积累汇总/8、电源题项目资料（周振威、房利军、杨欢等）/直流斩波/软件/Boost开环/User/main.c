#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "sys.h"
#include "usart.h"
#include "OLED.h"
#include "timer.h"
#include "key.h"
#include "ADC.h"
#include "auxiliary.h"
#include "pid.h"
#include "Kalman.h"

uint8_t Key_val;
uint16_t arr=3600;
uint16_t set_vol;

int main(void)
{
  delay_init();
	OLED_Init();
	key_init();
	TIME4_Init(3599,0);
	arr=3000;
	TIM_SetCompare1(TIM4,arr);	  //占空比50%
	TIM_SetCompare2(TIM4,arr);	  //占空比50%
	TIM_SetCompare3(TIM4,arr);	  //占空比50%
	TIM_SetCompare4(TIM4,arr);	  //占空比50%
	set_vol=1; 
	TIM_Cmd(TIM4, ENABLE);
	while (1)
	{
		Key_val=key_scan(0);
		if(Key_val != 0)
		{
				if(Key_val==1) 
				{
					set_vol=0; 
					TIM_Cmd(TIM4, DISABLE);
				}
				if(Key_val==5) 
				{
					set_vol=1;
					TIM_Cmd(TIM4, ENABLE);
				}
				if(Key_val==4)
				{
					 arr+=100;
					 TIM_SetCompare1(TIM4,arr);	  //占空比50%
					 TIM_SetCompare2(TIM4,arr);	  //占空比50%
					 TIM_SetCompare3(TIM4,arr);	  //占空比50%
					 TIM_SetCompare4(TIM4,arr);	  //占空比50%
				}
				if(Key_val==3)
				{
					 arr-=100;
					 TIM_SetCompare1(TIM4,arr);	  //占空比50%
					 TIM_SetCompare2(TIM4,arr);	  //占空比50%
					 TIM_SetCompare3(TIM4,arr);	  //占空比50%
					 TIM_SetCompare4(TIM4,arr);	  //占空比50%
				}
		}
		OLED_Printf(0, 16, OLED_8X16, "set Vol:%d  ", set_vol);
		OLED_Printf(0, 32, OLED_8X16, "arr:%d   ", arr);
		OLED_Update();
		delay_ms(20);
	}
}
