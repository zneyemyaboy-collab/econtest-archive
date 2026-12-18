/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    tim.h
  * @brief   本文件包含 tim.c 文件
  *          全部函数原型声明。
  ******************************************************************************
  * @attention
  *
  * 本文件基于 STMicroelectronics CubeMX 生成框架修改，
  * ST 原始部分版权归 STMicroelectronics 所有（见工程根目录 LICENSE）。
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* 防止递归包含的宏定义 -------------------------------------*/
#ifndef __TIM_H__
#define __TIM_H__

#ifdef __cplusplus
extern "C" {
#endif

/* 包含文件 ------------------------------------------------------------------*/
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

