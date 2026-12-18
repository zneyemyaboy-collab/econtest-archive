/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    hrtim.h
  * @brief   本文件包含 hrtim.c 文件
  *          全部函数的原型声明
  ******************************************************************************
  * @attention
  *
  * 本文件基于 STMicroelectronics CubeMX 生成框架修改，
  * ST 原始部分版权归 STMicroelectronics 所有（见工程根目录 LICENSE）。
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* 防止递归包含的宏定义 --------------------------------------------------------*/
#ifndef __HRTIM_H__
#define __HRTIM_H__

#ifdef __cplusplus
extern "C" {
#endif

/* 包含头文件 ----------------------------------------------------------------*/
#include "main.h"

extern HRTIM_HandleTypeDef hhrtim1;


void MX_HRTIM1_Init(void);
void HAL_HRTIM_MspPostInit(HRTIM_HandleTypeDef *hhrtim);
void HRTIM_Counters_StartSync(void);
void HRTIM_All_Start(void);

void SPWM1_Out(float duty,float cos_vol);
void SPWM2_Out(float duty,float cos_vol);
void SPWM3_Out(float duty,float cos_vol);
void SPWM4_Out(float duty,float cos_vol);
void SPWM5_Out(float duty,float cos_vol);
void SPWM6_Out(float duty,float cos_vol);


#ifdef __cplusplus
}
#endif

#endif /* __HRTIM_H__ */

