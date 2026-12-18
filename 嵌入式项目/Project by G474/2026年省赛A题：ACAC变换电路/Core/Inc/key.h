#ifndef __KEY_H
#define __KEY_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32g4xx_hal.h"

#define KEY1_PRES    1
#define KEY2_PRES    2
#define KEY3_PRES    3
#define KEY4_PRES    4
#define KEY5_PRES    5

#define KEY1_GPIO_PORT    GPIOE
#define KEY1_GPIO_PIN     GPIO_PIN_2

#define KEY2_GPIO_PORT    GPIOE
#define KEY2_GPIO_PIN     GPIO_PIN_5

#define KEY3_GPIO_PORT    GPIOF
#define KEY3_GPIO_PIN     GPIO_PIN_9

#define KEY4_GPIO_PORT    GPIOE
#define KEY4_GPIO_PIN     GPIO_PIN_3

#define KEY5_GPIO_PORT    GPIOF
#define KEY5_GPIO_PIN     GPIO_PIN_10

#define KEY1    HAL_GPIO_ReadPin(KEY1_GPIO_PORT, KEY1_GPIO_PIN)
#define KEY2    HAL_GPIO_ReadPin(KEY2_GPIO_PORT, KEY2_GPIO_PIN)
#define KEY3    HAL_GPIO_ReadPin(KEY3_GPIO_PORT, KEY3_GPIO_PIN)
#define KEY4    HAL_GPIO_ReadPin(KEY4_GPIO_PORT, KEY4_GPIO_PIN)
#define KEY5    HAL_GPIO_ReadPin(KEY5_GPIO_PORT, KEY5_GPIO_PIN)

void KEY_Init(void);
uint8_t KEY_Scan(uint8_t mode);

#ifdef __cplusplus
}
#endif

#endif
