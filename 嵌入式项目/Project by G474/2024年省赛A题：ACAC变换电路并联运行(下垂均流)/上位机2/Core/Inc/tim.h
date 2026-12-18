/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    tim.h
  * @brief   This file contains all the function prototypes for
  *          the tim.c file
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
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
#ifndef __TIM_H__
#define __TIM_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* USER CODE BEGIN Includes */
	
void TIM1_Start(void);
void TIM8_Start(void);
void TIM1_Stop(void);
void TIM8_Stop(void);
	
/* USER CODE END Includes */

extern TIM_HandleTypeDef htim1;
extern TIM_HandleTypeDef htim2;
extern TIM_HandleTypeDef htim3;
extern TIM_HandleTypeDef htim8;
extern TIM_HandleTypeDef htim6;

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

void MX_TIM1_Init(uint32_t ARR);
void MX_TIM8_Init(uint32_t ARR);
void MX_TIM2_Init(uint32_t ARR);
void MX_TIM3_Init(uint32_t ARR);
void MX_TIM6_Init(uint32_t ARR);
void HAL_TIM_MspPostInit(TIM_HandleTypeDef *htim);

/* USER CODE BEGIN Prototypes */
void SPWM7_Out(float duty,float cos_vol);
void SPWM8_Out(float duty,float cos_vol);
void SPWM9_Out(float duty,float cos_vol);
void SPWM10_Out(float duty,float cos_vol);
void SPWM11_Out(float duty,float cos_vol);
void SPWM12_Out(float duty,float cos_vol);

void SPWM7N_Out(float duty,float cos_vol);
void SPWM8N_Out(float duty,float cos_vol);
void SPWM9N_Out(float duty,float cos_vol);
void SPWM10N_Out(float duty,float cos_vol);
void SPWM11N_Out(float duty,float cos_vol);
void SPWM12N_Out(float duty,float cos_vol);
/* USER CODE END Prototypes */

#ifdef __cplusplus
}
#endif

#endif /* __TIM_H__ */

