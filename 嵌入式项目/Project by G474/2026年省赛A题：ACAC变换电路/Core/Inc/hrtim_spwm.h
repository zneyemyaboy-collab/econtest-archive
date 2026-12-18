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

#define HRTIM_PWM_HALF_PERIOD_TICKS  34000U
#define ACDC_PWM_MOD_LIMIT           0.95f  /* 整流控制器与驱动共用的调制上限 */

typedef struct
{
	uint32_t timer_e;
	uint32_t timer_a;
} ACDC_PWMCompare;

void MX_HRTIM1_Init(void);
void HAL_HRTIM_MspPostInit(HRTIM_HandleTypeDef *hhrtim);
void HRTIM_Counters_StartSync(void);
void HRTIM_All_Start(void);

/* 单相PFC整流全桥（Timer E + Timer A）单极性倍频调制。
 * E/A均为中心对齐10kHz，比较值互补，桥差模脉冲等效20kHz。
 * 调用示例：ACDC_PWMCompare cmp = ACDC_PWM_Out(Is_Ctrl); */
ACDC_PWMCompare ACDC_PWM_Out(float m);

/* 动态ADC采样点（Timer F CMP3 = ADC Trigger 1）更新，控制采样仍为20kHz。
 * 调用示例（每拍、在整流和逆变的比较值都写完之后）：
 *     ADC_TrigPoint_Update(cmp, INV.pwm.ta, INV.pwm.tb, INV.pwm.tc, DC_AC_State == 1U); */
void ADC_TrigPoint_Update(ACDC_PWMCompare rect_cmp,
                          float da, float db, float dc, uint8_t inv_running);


#ifdef __cplusplus
}
#endif

#endif /* __HRTIM_H__ */

