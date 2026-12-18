/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    cordic.h
  * @brief   CORDIC配置 - 用于三角函数硬件加速
  ******************************************************************************
  * @attention
  * Copyright (c) 2024 STMicroelectronics
  ******************************************************************************
  */
/* USER CODE END Header */

#ifndef __CORDIC_H__
#define __CORDIC_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "main.h"

extern CORDIC_HandleTypeDef hcordic;

/* CORDIC函数声明 */
void MX_CORDIC_Init(void);
void cordic_sin_cos(float angle_rad, float *p_sin, float *p_cos);
float cordic_sin(float angle_rad);
float cordic_cos(float angle_rad);

#ifdef __cplusplus
}
#endif

#endif /* __CORDIC_H__ */