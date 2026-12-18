/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2024 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32g4xx_hal.h"
	
/* Private includes ----------------------------------------------------------*/
#include "sys.h"
#include "gpio.h"
#include "key.h"
#include "hrtim.h"
#include "tim.h"
#include "dac.h"
#include "adc.h"
#include "usart.h"
#include "lcd.h"
#include "Encoder.h"
#include "MyIIC_Motor.h"
/* Exported functions prototypes ---------------------------------------------*/
#include "arm_math.h"
#include "math.h"
#include "pid.h"
#include "pfc.h"
#include "svpwm.h"
#include "Foc_pid.h"
void Error_Handler(void);

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
