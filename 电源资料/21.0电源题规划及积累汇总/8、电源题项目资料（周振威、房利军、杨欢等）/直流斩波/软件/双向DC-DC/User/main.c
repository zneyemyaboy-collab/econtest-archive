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

uint8_t mode=0;
uint8_t PWM_flag=0;

void En_init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC | RCC_APB2Periph_AFIO, ENABLE);
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_13;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOC,&GPIO_InitStructure);
	GPIO_WriteBit(GPIOC, GPIO_Pin_13, 0);
}

int main(void)
{
  delay_init();
	OLED_Init();
	key_init();
  En_init();
	TIME4_Init(7199,0);
	arr=3600;
	while (1)
	{
		Key_val=key_scan(0);
		if(Key_val != 0)
		{
				if(Key_val==1) 
				{
					set_vol=0; 
					PWM_flag=0;
					TIM_Cmd(TIM4, DISABLE);
					GPIO_WriteBit(GPIOC, GPIO_Pin_13, 0);
				}
				else if(Key_val==5) 
				{
					set_vol=1;
					PWM_flag=1;
					TIM_Cmd(TIM4, ENABLE);
					GPIO_WriteBit(GPIOC, GPIO_Pin_13, 1);
				}
				else if(Key_val==4) arr+=100;
				else if(Key_val==2) arr-=100;
				else if(Key_val==3)
				{
					if(mode==0) mode=1;
					else if(mode==1) mode=0;
				}
				if(mode==0 && PWM_flag==1) 
				{
					TIM_SetCompare1(TIM4,arr);
					TIM_SetCompare2(TIM4,7200);
				}
				else if(mode==1 && PWM_flag==1) 
				{
					TIM_SetCompare1(TIM4,7200);
					TIM_SetCompare2(TIM4,arr);
				}
		}
		OLED_Printf(0, 0, OLED_8X16, "mode:%d  ", mode);
		OLED_Printf(0, 16, OLED_8X16, "set Vol:%d  ", set_vol);
		OLED_Printf(0, 32, OLED_8X16, "arr:%d   ", arr);
		OLED_Update();
		delay_ms(20);
	}
}
