#ifndef __DRIVER_GPIO_H
#define __DRIVER_GPIO_H

#include "User_header.h"

#define LED1 PGout(13)
#define LED2 PGout(14)



void LED_Init(void);
void GPIO_Key_Init(void);
void GPIO_POW_Init(void);
void GPIO_Data_Init(void);

#endif

