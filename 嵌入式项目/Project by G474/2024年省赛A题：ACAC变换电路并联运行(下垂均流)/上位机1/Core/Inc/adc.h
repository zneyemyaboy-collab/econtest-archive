/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    adc.h
  * @brief   This file contains all the function prototypes for
  *          the adc.c file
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
#ifndef __ADC_H__
#define __ADC_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

extern ADC_HandleTypeDef hadc1;

extern ADC_HandleTypeDef hadc2;

extern ADC_HandleTypeDef hadc3;

extern ADC_HandleTypeDef hadc4;

extern ADC_HandleTypeDef hadc5;

extern uint16_t adc1_offset;
extern uint16_t adc2_offset;
extern uint16_t adc3_offset;
extern uint8_t adc_offset_calibration_ok;
extern uint32_t adc_offset_fail_mask;   /* bit0=uo(ADC1) bit1=I(ADC3) bit2=ui(ADC2) */

/* USER CODE BEGIN Private defines */

/* 输入电压(ui)采样通路就绪开关：PA4(ADC2_IN17)接好调理电路并标定Kui后改为1。
 * 悬空引脚的随机值会让校准失败，所以硬件没到位前必须保持0。 */
#define UI_SENSE_READY   0

/* USER CODE END Private defines */

void MX_ADC1_Init(void);
void MX_ADC2_Init(void);
void MX_ADC3_Init(void);
void MX_ADC4_Init(void);
void MX_ADC5_Init(void);

void MX_TIM3_Init_20kHz(void);

/* USER CODE BEGIN Prototypes */

/* 单通道偏置自动校准：指定一路ADC的DMA地址和偏置输出地址，
 * 整周期均值/交流自适应/重试全部自动，失败回退默认值 */
HAL_StatusTypeDef ADC_CalibrateChannelOffset(volatile const uint32_t *sample,
                                             uint16_t *offset_out);

/* 板级开机校准：逐通道调用上面的原语，失败位记入 adc_offset_fail_mask */
HAL_StatusTypeDef Board_CalibrateAdcOffsets(void);

/* USER CODE END Prototypes */

#ifdef __cplusplus
}
#endif

#endif /* __ADC_H__ */