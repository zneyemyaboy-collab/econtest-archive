#ifndef __KEY_H
#define __KEY_H

#include "sys.h"
#include "delay.h"

/******************************************************************************************/

/* 引脚 定义 */
#define KEY1        HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_15)                     /* 读取KEY1引脚 */
#define KEY2        HAL_GPIO_ReadPin(GPIOD,GPIO_PIN_9)                      /* 读取KEY2引脚 */
#define KEY3        HAL_GPIO_ReadPin(GPIOD,GPIO_PIN_11)                     /* 读取KEY3引脚 */
#define KEY4        HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_13)                     /* 读取KEY4引脚 */
//#define KEY5        HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_11)                     /* 读取KEY5引脚 */
#define KEY5        HAL_GPIO_ReadPin(GPIOA,GPIO_PIN_8)                     /* 读取KEY5引脚 */

#define KEY1_PRES    1                  /* KEY1按下 */
#define KEY2_PRES    2                  /* KEY2按下 */
#define KEY3_PRES    3                  /* KEY3按下 */
#define KEY4_PRES    4                  /* KEY4按下 */
#define KEY5_PRES    5                  /* KEY5按下 */

/******************************************************************************************/

void key_init(void);                    /* 按键初始化函数 */
uint8_t key_scan(uint8_t mode);         /* 按键扫描函数 */

#endif



