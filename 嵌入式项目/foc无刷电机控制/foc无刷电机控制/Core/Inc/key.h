#ifndef __KEY_H
#define __KEY_H

#include "main.h"

#define     KEY1 		HAL_GPIO_ReadPin(GPIOD, GPIO_PIN_15)

void KEY_Init(void);	//按键IO口初始化函数
uint16_t KEY_Scan(uint16_t mode);

#endif //__KEY_H











