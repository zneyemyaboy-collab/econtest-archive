#include "key.h"  
#include "led.h"  
/*************************************************************************************************
*	函 数 名:	KEY_Init
*	入口参数:	无
*	返 回 值:无
*	函数功能:	初始化按键引脚
*	说    明:配置为上拉输入			
*************************************************************************************************/
void KEY_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitTypeDef GPIO_InitStruct2 = {0};

	__HAL_RCC_GPIOD_CLK_ENABLE();						    // 开启时钟

	GPIO_InitStruct.Pin 	= GPIO_PIN_15;				// 按键引脚
	GPIO_InitStruct.Mode = GPIO_MODE_INPUT;	        // 输入模式	
	GPIO_InitStruct.Pull = GPIO_PULLUP;			    // 上拉
	
	HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);		
}

/*************************************************************************************************
*	函 数 名:	KEY_Scan
*	入口参数:	无
*	返 回 值:KEY_ON - 按键按下，KEY_OFF - 按键放开 
*	函数功能:	按键扫描
*	说    明:周期性调用该函数，根据返回值判断状态			
*************************************************************************************************/
uint16_t KEY_Scan(uint16_t mode)
{	 
    static u8 key_up = 1; //按键按松开标志
    if (mode) key_up = 1; //支持连按		  
    if (key_up && (KEY1 == 0))
    {
        HAL_Delay(10); // 去抖动
        key_up = 0;
        if (KEY1 == 0) return 1;
    }
    else if (KEY1 == 1)
        key_up = 1; 	    
    return 0; // 无按键按下
}






