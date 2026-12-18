#ifndef __KEY_H
#define __KEY_H

#include "stm32f10x.h"                  // Device header
#include "delay.h"

/******************************************************************************************/

/* 引脚 定义 */
#define KEY1        GPIO_ReadInputDataBit(GPIOA,GPIO_Pin_1)                     /* 读取KEY1引脚 */
#define KEY2        GPIO_ReadInputDataBit(GPIOA,GPIO_Pin_4)                      /* 读取KEY2引脚 */
#define KEY3        GPIO_ReadInputDataBit(GPIOA,GPIO_Pin_5)                     /* 读取KEY3引脚 */
#define KEY4        GPIO_ReadInputDataBit(GPIOA,GPIO_Pin_6)                     /* 读取KEY4引脚 */
#define KEY5        GPIO_ReadInputDataBit(GPIOA,GPIO_Pin_7)                     /* 读取KEY5引脚 */

#define KEY1_PRES    1                  /* KEY1按下 */
#define KEY2_PRES    2                  /* KEY2按下 */
#define KEY3_PRES    3                  /* KEY3按下 */
#define KEY4_PRES    4                  /* KEY4按下 */
#define KEY5_PRES    5                  /* KEY5按下 */

/******************************************************************************************/

void key_init(void);                    /* 按键初始化函数 */
uint8_t key_scan(uint8_t mode);         /* 按键扫描函数 */

#endif



