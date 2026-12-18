/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    adc.h
  * @brief   ADC 驱动接口（10 通道同步采样 + 逐通道偏置自动校准）
  *
  *          采样体制总览（详见 adc.c 文件头说明）：
  *          - ADC1..ADC5 全部由 HRTIM ADC 触发 1（Timer A CMP3，20kHz）同步触发
  *          - 各 ADC 以扫描+DMA 循环方式把结果搬入 ADCx_Data[]（定义在 main.c）
 *          - 每个 PWM 周期由同一 HRTIM 边沿启动；同一 ADC 的扫描 rank
 *            仍按顺序完成，ADC1 的完整序列作为控制数据就绪标志
  *
  *          偏置校准（自 2024省赛A题 工程原样移植）：
  *          - ADC_CalibrateChannelOffset(): 单通道偏置校准（原样函数）
  *          - Board_CalibrateAdcOffsets():  逐路调用上面的原样函数，每路一个偏置变量
  ******************************************************************************
  * @attention
  *
  * 本文件基于 STMicroelectronics CubeMX 生成框架修改，
  * ST 原始部分版权归 STMicroelectronics 所有（见工程根目录 LICENSE）。
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* 防止头文件重复包含 ---------------------------------------------------------*/
#ifndef __ADC_H__
#define __ADC_H__

#ifdef __cplusplus
extern "C" {
#endif

/* 头文件包含 -----------------------------------------------------------------*/
#include "main.h"

/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

extern ADC_HandleTypeDef hadc1;

extern ADC_HandleTypeDef hadc2;

extern ADC_HandleTypeDef hadc3;

extern ADC_HandleTypeDef hadc4;

extern ADC_HandleTypeDef hadc5;

/* USER CODE BEGIN Private defines */

/*----------------------------------------------------------------------------
 * DMA 缓冲长度（= 各 ADC 规则组转换数，ADC_TestMapping() 会静态自检）
 *----------------------------------------------------------------------------*/
#define ADC1_BUFFER_SIZE 3U
#define ADC2_BUFFER_SIZE 2U
#define ADC3_BUFFER_SIZE 3U
#define ADC4_BUFFER_SIZE 1U
#define ADC5_BUFFER_SIZE 1U
#define ADC_TOTAL_SAMPLE_COUNT 10U

/*----------------------------------------------------------------------------
 * 通道索引宏：ADCx_Data[] 下标 = 该通道在 ADCx 规则组中的秩(rank) - 1
 *
 * !!! 注意（历史教训，勿再踩）：
 * 下标必须与 adc.c 中 MX_ADCx_Init() 的 rank 配置严格一致，
 * ADC_TestMapping() 上电自检会核对本表，改动引脚/秩序后两处要同步改。
 * （2026-07 曾因两个宏值填错导致自检失败、上电即死机。）
 *
 * 2026-07-19 按"先做三相电压源"的阶段目标重排信号定义：
 *   相电压   Ua/Ub/Uc   = PA2 / PA4 / PE9
 *   源电流   Is_a/b/c   = PE14 / PE8 / PA3   （电压源输出电流）
 *   负载电流 IL_a/b/c   = PA0 / PB1 / PB2
 *   母线电压 VBUS       = PE13
 * 实际接线必须按此表执行；改线后用单相信号注入逐通道验证相序。
 *----------------------------------------------------------------------------*/
#define ADC3_VBUS_INDEX 2U  /* PE13 / ADC3_IN3  rank3 - 直流母线电压  */

#define ADC1_UA_INDEX   0U  /* PA2  / ADC1_IN3  rank1 - 相电压 Ua     */
#define ADC2_UB_INDEX   0U  /* PA4  / ADC2_IN17 rank1 - 相电压 Ub     */
#define ADC3_UC_INDEX   0U  /* PE9  / ADC3_IN2  rank1 - 相电压 Uc     */

#define ADC4_ISA_INDEX  0U  /* PE14 / ADC4_IN1  rank1 - 源电流 Is_a   */
#define ADC5_ISB_INDEX  0U  /* PE8  / ADC5_IN6  rank1 - 源电流 Is_b   */
#define ADC1_ISC_INDEX  1U  /* PA3  / ADC1_IN4  rank2 - 源电流 Is_c   */

#define ADC1_ILA_INDEX  2U  /* PA0  / ADC1_IN1  rank3 - 负载电流 IL_a */
#define ADC3_ILB_INDEX  1U  /* PB1  / ADC3_IN1  rank2 - 负载电流 IL_b */
#define ADC2_ILC_INDEX  1U  /* PB2  / ADC2_IN12 rank2 - 负载电流 IL_c */

/*----------------------------------------------------------------------------
 * 偏置校准结果：每路一个变量（counts，0..4095，静态中点标称 1.65V ≈ 2048），
 * 用法与源工程一致；校准失败的通道保持默认值 2048。
 * 母线电压(PE13)是单极性直流信号，没有"中点"，不参与此类校准。
 *----------------------------------------------------------------------------*/
extern uint16_t adc_offset_Ua,  adc_offset_Ub,  adc_offset_Uc;   /* 相电压   */
extern uint16_t adc_offset_ISa, adc_offset_ISb, adc_offset_ISc;  /* 源电流   */
extern uint16_t adc_offset_ILa, adc_offset_ILb, adc_offset_ILc;  /* 负载电流 */
extern uint8_t  adc_offset_calibration_ok;  /* 1 = 全部通道校准成功 */
extern uint32_t adc_offset_fail_mask;       /* 失败位掩码：bit0=Ua bit1=Ub bit2=Uc
                                               bit3=ISa bit4=ISb bit5=ISc
                                               bit6=ILa bit7=ILb bit8=ILc */

/* USER CODE END Private defines */

void MX_ADC1_Init(void);
void MX_ADC2_Init(void);
void MX_ADC3_Init(void);
void MX_ADC4_Init(void);
void MX_ADC5_Init(void);

uint8_t ADC_TestMapping(void);

/* DMA completion policy for the 20 kHz control loop:
 * ADC1 has the longest regular sequence. Keep only its transfer-complete IRQ
 * as the control trigger; disable all half-transfer IRQs and the other ADC
 * transfer-complete IRQs. DMA error IRQs remain enabled. */
void ADC_ControlSync_Enable(void);

/* USER CODE BEGIN Prototypes */

/* 单通道偏置自动校准原语：给定一路 ADC 的 DMA 缓冲地址与偏置输出地址。
 * 采样窗自动凑整到整数个工频周期(50Hz)，交流分量在整周期均值中抵消，
 * 只留直流偏置；带均值合法窗、削顶保护、失败重试，失败时回落默认值。
 * 前提：对应 ADC 已由 HRTIM 触发 + DMA 循环搬运（即 DMA 缓冲在持续刷新）。 */
HAL_StatusTypeDef ADC_CalibrateChannelOffset(volatile const uint32_t *sample,
                                             uint16_t *offset_out);

/* 板级偏置校准：逐路调用 ADC_CalibrateChannelOffset()，每路约 0.31s，
 * 九路全校约 2.8s；不需要校准的通道直接在函数里删掉对应行即可。
 * 失败的通道保持默认值 2048，并置位 adc_offset_fail_mask。
 * 调用时机：HAL_ADC_Start_DMA() 与 HRTIM_Counters_StartSync() 之后。 */
HAL_StatusTypeDef Board_CalibrateAdcOffsets(void);

/* USER CODE END Prototypes */

#ifdef __cplusplus
}
#endif

#endif /* __ADC_H__ */
