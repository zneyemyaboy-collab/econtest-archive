/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    hrtim.h
  * @brief   本文件包含 hrtim.c 文件
  *          所有函数的原型声明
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
#ifndef __HRTIM_H__
#define __HRTIM_H__

#ifdef __cplusplus
extern "C" {
#endif

/* 包含头文件 ------------------------------------------------------------------*/
#include "main.h"

extern HRTIM_HandleTypeDef hhrtim1;


void MX_HRTIM1_Init(void);
void HAL_HRTIM_MspPostInit(HRTIM_HandleTypeDef *hhrtim);
void HRTIM_Counters_StartSync(void);
void HRTIM_All_Start(void);

/* 三相补偿桥专用接口。
 * 实际接线：A相=Timer A，B相=Timer B，C相=Timer E；其余三对始终不使能。
 * duty 输入范围为 0..1，驱动内部还会执行有限值、最小脉宽和最大脉宽钳位。 */
#define HRTIM_COMP_PWM_PERIOD_TICKS  34000U
void HRTIM_CompBridge_SetDuty(float duty_a, float duty_b, float duty_c);
HAL_StatusTypeDef HRTIM_CompBridge_Start(void);
void HRTIM_CompBridge_Stop(void);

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

