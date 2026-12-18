#include "key.h"
#include "delay.h" 

//按键初始化函数
void KEY_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE); // 使能GPIOD时钟  
	  RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOD, ENABLE); // 使能GPIOD时钟

    // 初始化PG2-G8引脚为输入模式
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9 | GPIO_Pin_11;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN;         // 普通输入模式
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;    // 100MHz
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;       // 下拉      
    GPIO_Init(GPIOD, &GPIO_InitStructure);           
		GPIO_InitStructure.GPIO_Pin = GPIO_Pin_11 | GPIO_Pin_13 | GPIO_Pin_15;
	  GPIO_Init(GPIOB, &GPIO_InitStructure);  
}

//按键处理函数
//返回按键值
//mode:0,不支持连续按;1,支持连续按;
//0，没有任何按键按下
//1，KEY1按下
//2，KEY2按下
//3，KEY3按下 
//3，KEY4按下 
//3，KEY5按下 
//注意此函数有响应优先级,KEY1>KEY2>KEY3>KEY4>KEY5!!
u8 KEY_Scan(u8 mode)
{	 
    static u8 key_up = 1; //按键按松开标志
    if (mode) key_up = 1; //支持连按		  
    if (key_up && (KEY1 == 0 || KEY2 == 0 || KEY3 == 0 || KEY4 == 0 || KEY5 == 0))
    {
        delay_ms(10); // 去抖动
        key_up = 0;
        if (KEY1 == 0) return KEY1_PRES;
        else if (KEY2 == 0) return KEY2_PRES;
        else if (KEY3 == 0) return KEY3_PRES;
        else if (KEY4 == 0) return KEY4_PRES;
        else if (KEY5 == 0) return KEY5_PRES;
    }
    else if (KEY1 == 1 && KEY2 == 1 && KEY3 == 1 && KEY4 == 1 && KEY5 == 1)
        key_up = 1; 	    
    return 0; // 无按键按下
}





















