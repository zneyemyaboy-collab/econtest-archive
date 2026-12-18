/*************************************头文件************************************/
//系统头文件
#include "sys.h"
#include "usart.h"
#include "delay.h"
//算法头文件
#include "math.h"
#include "arm_math.h"
//外设头文件
#include "key.h"
#include "DMA_PWM.h"
#include "OLED.h"

/************************************变量定义***********************************/
u8 Key_val;
u16 F=50;

/************************************函数定义***********************************/
void Init_ALL(void);           //初始化外设
void Menu_Show(void);          //屏幕显示
void Key_Control(void);

/*************************************主函数************************************/
int main(void)
{
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
    delay_init(168);    
    Init_ALL();
    while (1)
    {
        Key_Control();
		Menu_Show();
		delay_ms(20);
	}
}

/*************************************其他函数************************************/
//外设初始化
void Init_ALL()
{
    KEY_Init();                        	 //初始化按键
    OLED_Init();	                     //初始化OLED屏幕
	DMA_PWM_Init();               	     //整流定时器 
}

//按键控制
void Key_Control()
{
		Key_val=KEY_Scan(0);
	
		if(Key_val==2)
		{
			F+=50;
			arr=420000/F;
			DMA_PWM_Init();
		}
		if(Key_val==1)
		{
			if(F>50)F-=50;
			arr=420000/F;
			DMA_PWM_Init();
		}
}

//屏幕显示
void Menu_Show(void)
{
	 OLED_Printf(1,1,"F:%d",F); 
}
