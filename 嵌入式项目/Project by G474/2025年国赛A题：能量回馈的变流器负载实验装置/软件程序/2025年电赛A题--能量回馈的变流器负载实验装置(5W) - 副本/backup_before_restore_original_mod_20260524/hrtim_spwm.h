/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    hrtim.h
  * @brief   This file contains all the function prototypes for
  *          the hrtim.c file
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
#ifndef __HRTIM_H__
#define __HRTIM_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "main.h"

extern HRTIM_HandleTypeDef hhrtim1;


void MX_HRTIM1_Init(void);
void HAL_HRTIM_MspPostInit(HRTIM_HandleTypeDef *hhrtim);
void HRTIM_All_Start(void);

void SPWM1_Out(float duty,float cos_vol);
void SPWM2_Out(float duty,float cos_vol);
void SPWM3_Out(float duty,float cos_vol);
void SPWM4_Out(float duty,float cos_vol);
void SPWM5_Out(float duty,float cos_vol);
void SPWM6_Out(float duty,float cos_vol);
void Unipolar_FullBridge_Out(float normalized_ref);
void Unipolar_ThreePhase_Out(float modulation, float sin_theta, float cos_theta);
void Unipolar_ThreePhase_AlphaBeta_Out(float v_alpha, float v_beta, float Udc);


#ifdef __cplusplus
}
#endif

#endif /* __HRTIM_H__ */

