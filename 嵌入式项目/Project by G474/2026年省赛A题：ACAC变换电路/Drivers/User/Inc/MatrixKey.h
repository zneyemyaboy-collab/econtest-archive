#ifndef __MATRIXKEY_H
#define __MATRIXKEY_H

#include "stm32g4xx_hal.h"

#define KEY_ROW1_PIN    GPIO_PIN_3
#define KEY_ROW2_PIN    GPIO_PIN_4
#define KEY_ROW3_PIN    GPIO_PIN_5
#define KEY_ROW4_PIN    GPIO_PIN_6
#define KEY_ROW_PORT    GPIOD

#define KEY_COL1_PIN    GPIO_PIN_0
#define KEY_COL2_PIN    GPIO_PIN_1
#define KEY_COL3_PIN    GPIO_PIN_4
#define KEY_COL4_PIN    GPIO_PIN_5
#define KEY_COL_PORT    GPIOA

#define KEY_A   4
#define KEY_B   8
#define KEY_C   12

void MatrixKey_Init(void);
uint8_t MatrixKey_Scan(void);

#endif
