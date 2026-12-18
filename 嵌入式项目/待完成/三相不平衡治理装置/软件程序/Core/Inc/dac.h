/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    dac.h
  * @brief   本文件包含 dac.c 文件的
  *          全部函数原型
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
#ifndef __DAC_H__
#define __DAC_H__

#ifdef __cplusplus
extern "C" {
#endif

/* 头文件包含 ------------------------------------------------------------------*/
#include "main.h"

/* USER CODE BEGIN Includes */
	
void DAC_All_Init(void);
void DAC_All_Stop(void);

/* USER CODE END Includes */

extern DAC_HandleTypeDef hdac1;

extern DAC_HandleTypeDef hdac2;

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

void MX_DAC1_Init(void);
void MX_DAC2_Init(void);

/* USER CODE BEGIN Prototypes */

/* USER CODE END Prototypes */

#ifdef __cplusplus
}
#endif

#endif /* __DAC_H__ */

