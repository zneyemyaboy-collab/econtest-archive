/************************************************
STM32H743 裸机开发
          HAL库版本
作者：ZhouA  VERSION 1.0
************************************************/
#include "key.h"
/******************************************************************************
		 函数说明：按键初始化函数
		 入口数据：无
		 返回值：无
 *****************************************************************************/
void key_init(void)
{

	    GPIO_InitTypeDef gpio_init_struct;                          /* GPIO配置参数存储变量 */
    __HAL_RCC_GPIOD_CLK_ENABLE();                               /* KEY时钟使能 */
	  __HAL_RCC_GPIOB_CLK_ENABLE();
	  __HAL_RCC_GPIOA_CLK_ENABLE();
    /* KEY1-5引脚 */
    gpio_init_struct.Pin = GPIO_PIN_9 | GPIO_PIN_11;                      
    gpio_init_struct.Mode = GPIO_MODE_INPUT;                    /* 输入 */
    gpio_init_struct.Pull = GPIO_PULLUP;                        /* 上拉 */
    gpio_init_struct.Speed = GPIO_SPEED_FREQ_HIGH;              /* 高速 */
    HAL_GPIO_Init(GPIOD, &gpio_init_struct);            /* KEY引脚模式设置,上拉输入 */
	

	  gpio_init_struct.Pin =  GPIO_PIN_13 | GPIO_PIN_15;//|GPIO_PIN_11;
	  HAL_GPIO_Init(GPIOB, &gpio_init_struct);            /* KEY引脚模式设置,上拉输入 */
	
		  gpio_init_struct.Pin =  GPIO_PIN_8;
	  HAL_GPIO_Init(GPIOA, &gpio_init_struct);            /* KEY引脚模式设置,上拉输入 */
}
/******************************************************************************
			函数说明：按键扫描函数
			注意事项：该函数有响应优先级(同时按下多个按键): KEY5 > KEY4 > KEY3 > KEY2 > KEY1!!！
			入口数据：mode:0 / 1 
								具体含义如下:
								0,  不支持连续按(当按键按下不放时, 只有第一次调用会返回键值,
										必须松开以后, 再次按下才会返回其他键值)
								1,  支持连续按(当按键按下不放时, 每次调用该函数都会返回键值)
			返回值：键值, 定义如下:
									KEY1_PRES, 1, KEY1按下
									KEY2_PRES, 2, KEY2按下
									KEY3_PRES, 3, KEY3按下
									KEY4_PRES, 4, KEY4按下
									KEY5_PRES, 5, KEY5按下
*****************************************************************************/
uint8_t key_scan(uint8_t mode)
{
    static uint8_t key_up = 1;  /* 按键按松开标志 */
    uint8_t keyval = 0;

    if (mode) key_up = 1;       /* 支持连按 */

    if (key_up && (KEY1 == 0 || KEY2 == 0 || KEY3 == 0 || KEY4 == 0 || KEY5 == 0))  /* 按键松开标志为1, 且有任意一个按键按下了 */
    {
        delay_ms(10);           /* 去抖动 */
        key_up = 0;

        if (KEY1 == 0)  keyval = KEY1_PRES;

        if (KEY2 == 0)  keyval = KEY2_PRES;

        if (KEY3 == 0)  keyval = KEY3_PRES;

        if (KEY4 == 0)  keyval = KEY4_PRES;
			  
			  if (KEY5 == 0)  keyval = KEY5_PRES;
    }
		
    else if (KEY1 == 1 && KEY2 == 1 && KEY3 == 1 && KEY4 == 1 && KEY5 == 1)         /* 没有任何按键按下, 标记按键松开 */
    {
        key_up = 1;
    }

    return keyval;              /* 返回键值 */
}


