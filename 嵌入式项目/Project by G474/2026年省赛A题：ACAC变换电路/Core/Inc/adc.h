#ifndef __ADC_H__
#define __ADC_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

/* 现有硬件接出五路外部ADC，全部为单通道、单序列、固定VDDA换算。 */
#define ADC1_BUFFER_SIZE 1U  /* PA2  / ADC1_IN3  */
#define ADC2_BUFFER_SIZE 1U  /* PA4  / ADC2_IN17 */
#define ADC3_BUFFER_SIZE 1U  /* PE9  / ADC3_IN2  */
#define ADC4_BUFFER_SIZE 1U  /* PE14 / ADC4_IN1  */
#define ADC5_BUFFER_SIZE 1U  /* PE8  / ADC5_IN6  */
#define ADC_TOTAL_SAMPLE_COUNT 5U

#define ADC1_INDEX 0U
#define ADC2_INDEX 0U
#define ADC3_INDEX 0U
#define ADC4_INDEX 0U
#define ADC5_INDEX 0U

extern ADC_HandleTypeDef hadc1;
extern ADC_HandleTypeDef hadc2;
extern ADC_HandleTypeDef hadc3;
extern ADC_HandleTypeDef hadc4;
extern ADC_HandleTypeDef hadc5;

extern DMA_HandleTypeDef hdma_adc1;
extern DMA_HandleTypeDef hdma_adc2;
extern DMA_HandleTypeDef hdma_adc3;
extern DMA_HandleTypeDef hdma_adc4;
extern DMA_HandleTypeDef hdma_adc5;

/* 缓冲由 main.c 唯一定义；DMA 循环写入，应用层只读。 */
extern uint32_t ADC1_Data[ADC1_BUFFER_SIZE];
extern uint32_t ADC2_Data[ADC2_BUFFER_SIZE];
extern uint32_t ADC3_Data[ADC3_BUFFER_SIZE];
extern uint32_t ADC4_Data[ADC4_BUFFER_SIZE];
extern uint32_t ADC5_Data[ADC5_BUFFER_SIZE];

/* 上电零输入校准结果，单位为 12 位 ADC 码值。 */
extern uint16_t adc_offset_adc1;
extern uint16_t adc_offset_adc2;
extern uint16_t adc_offset_adc3;
extern uint16_t adc_offset_adc4;
extern uint16_t adc_offset_adc5;
extern volatile uint8_t adc_offset_calibration_busy;
extern volatile uint8_t adc_offset_calibration_ok;
extern volatile uint32_t adc_offset_fail_mask;

void MX_ADC1_Init(void);
void MX_ADC2_Init(void);
void MX_ADC3_Init(void);
void MX_ADC4_Init(void);
void MX_ADC5_Init(void);

uint8_t ADC_TestMapping(void);
void ADC_ControlSync_Enable(void);
HAL_StatusTypeDef ADC_CalibrateChannelOffset(volatile const uint32_t *sample,
                                             uint16_t *offset_out);
HAL_StatusTypeDef Board_CalibrateAdcOffsets(void);

#ifdef __cplusplus
}
#endif

#endif /* __ADC_H__ */
