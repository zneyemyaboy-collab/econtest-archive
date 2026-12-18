/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : main.c 文件的头文件。
  *                   本文件包含应用程序的公共定义。
  ******************************************************************************
  * @attention
  *
  * 本文件基于 STMicroelectronics CubeMX 生成框架修改，
  * ST 原始部分版权归 STMicroelectronics 所有（见工程根目录 LICENSE）。
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* 防止递归包含的宏定义 ---------------------------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* 头文件包含 ------------------------------------------------------------------*/
#include "stm32g4xx_hal.h"
#include "arm_math.h"
#include "math.h"
#include "sys.h"
	
/* 私有头文件包含 ---------------------------------------------------------------*/
#include "gpio.h"
#include "key.h"
#include "hrtim_spwm.h"
#include "tim.h"
#include "adc.h"
#include "usart.h"
#include "lcd.h"
	
/* 导出函数原型 -----------------------------------------------------------------*/
#include "PR.h"
#include "pid.h"
#include "pfc.h"
#include "svpwm.h"
#include "DPWMA.h"
#include "cordic.h"
#include "dma.h"
#include "rpt.h"
#include "IIR.h"
#include "Repetitive_Control.h"
#include "Simple_LP.h"
#include "protect_hw.h"
#include "meter_channel.h"
void Error_Handler(void);

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
