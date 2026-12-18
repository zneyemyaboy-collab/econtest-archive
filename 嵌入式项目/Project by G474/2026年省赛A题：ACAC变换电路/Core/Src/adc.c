/**
  ******************************************************************************
  * @file    adc.c
  * @brief   五路 ADC 同步采样驱动
  *
  * HRTIM Timer A 的 CMP3 产生 ADC Trigger 1。五个 ADC 在同一触发沿启动，
  * 分别经 DMA1 Channel1..5 循环写入缓冲。当前硬件接线固定为：
  * ADC1/PA2，ADC2/PA4，ADC3/PE9，ADC4/PE14，ADC5/PE8。
  * 五路ADC均为单通道、单序列，换算统一使用固定3.3V VDDA。
  ******************************************************************************
  */

#include "adc.h"

ADC_HandleTypeDef hadc1;
ADC_HandleTypeDef hadc2;
ADC_HandleTypeDef hadc3;
ADC_HandleTypeDef hadc4;
ADC_HandleTypeDef hadc5;

DMA_HandleTypeDef hdma_adc1;
DMA_HandleTypeDef hdma_adc2;
DMA_HandleTypeDef hdma_adc3;
DMA_HandleTypeDef hdma_adc4;
DMA_HandleTypeDef hdma_adc5;

static uint32_t adc12_clock_users = 0U;
static uint32_t adc345_clock_users = 0U;

/* 校准时长覆盖整工频周期，避免把 50 Hz 交流量误当作直流偏置。 */
#define ADC_OFFSET_SAMPLE_COUNT          256U
#define ADC_OFFSET_SETTLE_TIME_MS         50U
#define ADC_OFFSET_SAMPLE_INTERVAL_MS      1U
#define ADC_OFFSET_DEFAULT_COUNTS       2048U
#define ADC_OFFSET_VALID_MIN_COUNTS     1024U
#define ADC_OFFSET_VALID_MAX_COUNTS     3072U
#define ADC_OFFSET_MAX_SPAN_COUNTS       200U
#define ADC_OFFSET_CAL_RETRY_COUNT         3U
#define ADC_OFFSET_CLIP_GUARD              8U
#define ADC_OFFSET_LINE_PERIOD_MS         20U
#define ADC_12BIT_MASK                 0x0FFFU

uint16_t adc_offset_adc1 = ADC_OFFSET_DEFAULT_COUNTS;
uint16_t adc_offset_adc2 = ADC_OFFSET_DEFAULT_COUNTS;
uint16_t adc_offset_adc3 = ADC_OFFSET_DEFAULT_COUNTS;
uint16_t adc_offset_adc4 = ADC_OFFSET_DEFAULT_COUNTS;
uint16_t adc_offset_adc5 = ADC_OFFSET_DEFAULT_COUNTS;
volatile uint8_t adc_offset_calibration_busy = 0U;
volatile uint8_t adc_offset_calibration_ok = 0U;
volatile uint32_t adc_offset_fail_mask = 0U;

static void ADC12_PeriphClockConfig(void)
{
  RCC_PeriphCLKInitTypeDef periph_clk = {0};

  periph_clk.PeriphClockSelection = RCC_PERIPHCLK_ADC12;
  periph_clk.Adc12ClockSelection = RCC_ADC12CLKSOURCE_SYSCLK;
  if (HAL_RCCEx_PeriphCLKConfig(&periph_clk) != HAL_OK)
  {
    Error_Handler();
  }

  if (++adc12_clock_users == 1U)
  {
    __HAL_RCC_ADC12_CLK_ENABLE();
  }
}

static void ADC345_PeriphClockConfig(void)
{
  RCC_PeriphCLKInitTypeDef periph_clk = {0};

  periph_clk.PeriphClockSelection = RCC_PERIPHCLK_ADC345;
  periph_clk.Adc345ClockSelection = RCC_ADC345CLKSOURCE_SYSCLK;
  if (HAL_RCCEx_PeriphCLKConfig(&periph_clk) != HAL_OK)
  {
    Error_Handler();
  }

  if (++adc345_clock_users == 1U)
  {
    __HAL_RCC_ADC345_CLK_ENABLE();
  }
}

static void ADC_DMA_Config(ADC_HandleTypeDef *hadc,
                           DMA_HandleTypeDef *hdma,
                           DMA_Channel_TypeDef *instance,
                           uint32_t request,
                           IRQn_Type irq)
{
  hdma->Instance = instance;
  hdma->Init.Request = request;
  hdma->Init.Direction = DMA_PERIPH_TO_MEMORY;
  hdma->Init.PeriphInc = DMA_PINC_DISABLE;
  hdma->Init.MemInc = DMA_MINC_ENABLE;
  hdma->Init.PeriphDataAlignment = DMA_PDATAALIGN_WORD;
  hdma->Init.MemDataAlignment = DMA_MDATAALIGN_WORD;
  hdma->Init.Mode = DMA_CIRCULAR;
  hdma->Init.Priority = DMA_PRIORITY_HIGH;

  if (HAL_DMA_Init(hdma) != HAL_OK)
  {
    Error_Handler();
  }

  __HAL_LINKDMA(hadc, DMA_Handle, *hdma);
  HAL_NVIC_SetPriority(irq, 0, 0);
  HAL_NVIC_EnableIRQ(irq);
}

static void ADC_InitCommon(ADC_HandleTypeDef *hadc)
{
  hadc->Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
  hadc->Init.Resolution = ADC_RESOLUTION_12B;
  hadc->Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc->Init.GainCompensation = 0;
  hadc->Init.ScanConvMode = ADC_SCAN_DISABLE;
  hadc->Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  hadc->Init.LowPowerAutoWait = DISABLE;
  hadc->Init.ContinuousConvMode = DISABLE;
  hadc->Init.NbrOfConversion = 1U;
  hadc->Init.DiscontinuousConvMode = DISABLE;
  hadc->Init.ExternalTrigConv = ADC_EXTERNALTRIG_HRTIM_TRG1;
  hadc->Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_RISING;
  hadc->Init.DMAContinuousRequests = ENABLE;
  hadc->Init.Overrun = ADC_OVR_DATA_PRESERVED;
  hadc->Init.OversamplingMode = DISABLE;
}

static void ADC_ConfigRegularChannel(ADC_HandleTypeDef *hadc, uint32_t channel)
{
  ADC_ChannelConfTypeDef config = {0};

  config.Channel = channel;
  config.Rank = ADC_REGULAR_RANK_1;
  config.SamplingTime = ADC_SAMPLETIME_47CYCLES_5;
  config.SingleDiff = ADC_SINGLE_ENDED;
  config.OffsetNumber = ADC_OFFSET_NONE;
  config.Offset = 0;

  if (HAL_ADC_ConfigChannel(hadc, &config) != HAL_OK)
  {
    Error_Handler();
  }
}

static void ADC_InitOne(ADC_HandleTypeDef *hadc, ADC_TypeDef *instance,
                        uint32_t channel)
{
  hadc->Instance = instance;
  ADC_InitCommon(hadc);

  if (HAL_ADC_Init(hadc) != HAL_OK)
  {
    Error_Handler();
  }

  ADC_ConfigRegularChannel(hadc, channel);

  if (HAL_ADCEx_Calibration_Start(hadc, ADC_SINGLE_ENDED) != HAL_OK)
  {
    Error_Handler();
  }
}

void MX_ADC1_Init(void) { ADC_InitOne(&hadc1, ADC1, ADC_CHANNEL_3); }
void MX_ADC2_Init(void) { ADC_InitOne(&hadc2, ADC2, ADC_CHANNEL_17); }
void MX_ADC3_Init(void) { ADC_InitOne(&hadc3, ADC3, ADC_CHANNEL_2); }

void MX_ADC4_Init(void) { ADC_InitOne(&hadc4, ADC4, ADC_CHANNEL_1); }

void MX_ADC5_Init(void) { ADC_InitOne(&hadc5, ADC5, ADC_CHANNEL_6); }

/*
 * 五路DMA均关闭无用的半传输中断。
 * ADC1~ADC3保留完成中断以汇齐控制帧；ADC4/ADC5只靠DMA循环刷新缓冲，
 * 正常完成无需进入CPU，仍保留DMA传输错误中断。
 */
void ADC_ControlSync_Enable(void)
{
  __HAL_DMA_DISABLE_IT(&hdma_adc1, DMA_IT_HT);
  __HAL_DMA_DISABLE_IT(&hdma_adc2, DMA_IT_HT);
  __HAL_DMA_DISABLE_IT(&hdma_adc3, DMA_IT_HT);
  __HAL_DMA_DISABLE_IT(&hdma_adc4, DMA_IT_HT);
  __HAL_DMA_DISABLE_IT(&hdma_adc5, DMA_IT_HT);
  __HAL_DMA_DISABLE_IT(&hdma_adc4, DMA_IT_TC);
  __HAL_DMA_DISABLE_IT(&hdma_adc5, DMA_IT_TC);
}

/*
 * 对一条持续刷新的 DMA 缓冲计算中点偏置。
 * 采样时间约为 260 ms，覆盖 13 个 50 Hz 工频周期；若外部信号有交流分量，
 * 其均值不会被误计为直流偏置。异常或削顶时保留默认中点值。
 */
HAL_StatusTypeDef ADC_CalibrateChannelOffset(volatile const uint32_t *sample,
                                             uint16_t *offset_out)
{
  uint32_t retry;
  uint32_t sample_count;

  if ((sample == NULL) || (offset_out == NULL))
  {
    return HAL_ERROR;
  }

  *offset_out = ADC_OFFSET_DEFAULT_COUNTS;
  sample_count = ADC_OFFSET_SAMPLE_COUNT;
  sample_count = ((sample_count + ADC_OFFSET_LINE_PERIOD_MS - 1U) /
                  ADC_OFFSET_LINE_PERIOD_MS) * ADC_OFFSET_LINE_PERIOD_MS;

  for (retry = 0U; retry < ADC_OFFSET_CAL_RETRY_COUNT; retry++)
  {
    uint32_t index;
    uint32_t sum = 0U;
    uint16_t min_value = ADC_12BIT_MASK;
    uint16_t max_value = 0U;
    uint32_t next_tick;
    uint16_t average;

    HAL_Delay(ADC_OFFSET_SETTLE_TIME_MS);
    next_tick = HAL_GetTick();

    for (index = 0U; index < sample_count; index++)
    {
      uint16_t value;

      while ((int32_t)(HAL_GetTick() - next_tick) < 0)
      {
      }
      next_tick += ADC_OFFSET_SAMPLE_INTERVAL_MS;

      value = (uint16_t)(*sample & ADC_12BIT_MASK);
      sum += value;
      if (value < min_value) { min_value = value; }
      if (value > max_value) { max_value = value; }
    }

    average = (uint16_t)(sum / sample_count);
    if ((average < ADC_OFFSET_VALID_MIN_COUNTS) ||
        (average > ADC_OFFSET_VALID_MAX_COUNTS))
    {
      continue;
    }

    if (((uint32_t)max_value - min_value) > ADC_OFFSET_MAX_SPAN_COUNTS)
    {
      if ((min_value <= ADC_OFFSET_CLIP_GUARD) ||
          (max_value >= (ADC_12BIT_MASK - ADC_OFFSET_CLIP_GUARD)))
      {
        continue;
      }
    }

    *offset_out = average;
    return HAL_OK;
  }

  return HAL_ERROR;
}

/* 在 HRTIM 触发和 DMA 循环传输已启动后调用，逐路保存当前硬件直流偏置。 */
HAL_StatusTypeDef Board_CalibrateAdcOffsets(void)
{
  HAL_StatusTypeDef status = HAL_OK;

  adc_offset_calibration_busy = 1U;
  adc_offset_calibration_ok = 0U;
  adc_offset_fail_mask = 0U;

  if (ADC_CalibrateChannelOffset(&ADC1_Data[ADC1_INDEX], &adc_offset_adc1) != HAL_OK)
  {
    adc_offset_fail_mask |= (1U << 0);
    status = HAL_ERROR;
  }
  if (ADC_CalibrateChannelOffset(&ADC2_Data[ADC2_INDEX], &adc_offset_adc2) != HAL_OK)
  {
    adc_offset_fail_mask |= (1U << 1);
    status = HAL_ERROR;
  }
  if (ADC_CalibrateChannelOffset(&ADC3_Data[ADC3_INDEX], &adc_offset_adc3) != HAL_OK)
  {
    adc_offset_fail_mask |= (1U << 2);
    status = HAL_ERROR;
  }
  if (ADC_CalibrateChannelOffset(&ADC4_Data[ADC4_INDEX], &adc_offset_adc4) != HAL_OK)
  {
    adc_offset_fail_mask |= (1U << 3);
    status = HAL_ERROR;
  }
  if (ADC_CalibrateChannelOffset(&ADC5_Data[ADC5_INDEX], &adc_offset_adc5) != HAL_OK)
  {
    adc_offset_fail_mask |= (1U << 4);
    status = HAL_ERROR;
  }

  adc_offset_calibration_ok = (status == HAL_OK) ? 1U : 0U;
  adc_offset_calibration_busy = 0U;
  return status;
}

void DMA1_Channel1_IRQHandler(void) { HAL_DMA_IRQHandler(&hdma_adc1); }
void DMA1_Channel2_IRQHandler(void) { HAL_DMA_IRQHandler(&hdma_adc2); }
void DMA1_Channel3_IRQHandler(void) { HAL_DMA_IRQHandler(&hdma_adc3); }
void DMA1_Channel4_IRQHandler(void) { HAL_DMA_IRQHandler(&hdma_adc4); }
void DMA1_Channel5_IRQHandler(void) { HAL_DMA_IRQHandler(&hdma_adc5); }

void HAL_ADC_MspInit(ADC_HandleTypeDef *adcHandle)
{
  GPIO_InitTypeDef gpio = {0};

  if (adcHandle->Instance == ADC1)
  {
    ADC12_PeriphClockConfig();
    __HAL_RCC_GPIOA_CLK_ENABLE();
    gpio.Pin = GPIO_PIN_2;
    gpio.Mode = GPIO_MODE_ANALOG;
    gpio.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &gpio);
    ADC_DMA_Config(adcHandle, &hdma_adc1, DMA1_Channel1,
                   DMA_REQUEST_ADC1, DMA1_Channel1_IRQn);
  }
  else if (adcHandle->Instance == ADC2)
  {
    ADC12_PeriphClockConfig();
    __HAL_RCC_GPIOA_CLK_ENABLE();
    gpio.Pin = GPIO_PIN_4;
    gpio.Mode = GPIO_MODE_ANALOG;
    gpio.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &gpio);
    ADC_DMA_Config(adcHandle, &hdma_adc2, DMA1_Channel2,
                   DMA_REQUEST_ADC2, DMA1_Channel2_IRQn);
  }
  else if (adcHandle->Instance == ADC3)
  {
    ADC345_PeriphClockConfig();
    __HAL_RCC_GPIOE_CLK_ENABLE();
    gpio.Pin = GPIO_PIN_9;
    gpio.Mode = GPIO_MODE_ANALOG;
    gpio.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOE, &gpio);
    ADC_DMA_Config(adcHandle, &hdma_adc3, DMA1_Channel3,
                   DMA_REQUEST_ADC3, DMA1_Channel3_IRQn);
  }
  else if (adcHandle->Instance == ADC4)
  {
    ADC345_PeriphClockConfig();
    __HAL_RCC_GPIOE_CLK_ENABLE();
    gpio.Pin = GPIO_PIN_14;
    gpio.Mode = GPIO_MODE_ANALOG;
    gpio.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOE, &gpio);
    ADC_DMA_Config(adcHandle, &hdma_adc4, DMA1_Channel4,
                   DMA_REQUEST_ADC4, DMA1_Channel4_IRQn);
  }
  else if (adcHandle->Instance == ADC5)
  {
    ADC345_PeriphClockConfig();
    __HAL_RCC_GPIOE_CLK_ENABLE();
    gpio.Pin = GPIO_PIN_8;
    gpio.Mode = GPIO_MODE_ANALOG;
    gpio.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOE, &gpio);
    ADC_DMA_Config(adcHandle, &hdma_adc5, DMA1_Channel5,
                   DMA_REQUEST_ADC5, DMA1_Channel5_IRQn);
  }
}

void HAL_ADC_MspDeInit(ADC_HandleTypeDef *adcHandle)
{
  if (adcHandle->DMA_Handle != NULL)
  {
    HAL_DMA_DeInit(adcHandle->DMA_Handle);
  }

  if (adcHandle->Instance == ADC1)
  {
    HAL_NVIC_DisableIRQ(DMA1_Channel1_IRQn);
    HAL_GPIO_DeInit(GPIOA, GPIO_PIN_2);
    if ((adc12_clock_users > 0U) && (--adc12_clock_users == 0U))
    {
      __HAL_RCC_ADC12_CLK_DISABLE();
    }
  }
  else if (adcHandle->Instance == ADC2)
  {
    HAL_NVIC_DisableIRQ(DMA1_Channel2_IRQn);
    HAL_GPIO_DeInit(GPIOA, GPIO_PIN_4);
    if ((adc12_clock_users > 0U) && (--adc12_clock_users == 0U))
    {
      __HAL_RCC_ADC12_CLK_DISABLE();
    }
  }
  else if (adcHandle->Instance == ADC3)
  {
    HAL_NVIC_DisableIRQ(DMA1_Channel3_IRQn);
    HAL_GPIO_DeInit(GPIOE, GPIO_PIN_9);
    if ((adc345_clock_users > 0U) && (--adc345_clock_users == 0U))
    {
      __HAL_RCC_ADC345_CLK_DISABLE();
    }
  }
  else if (adcHandle->Instance == ADC4)
  {
    HAL_NVIC_DisableIRQ(DMA1_Channel4_IRQn);
    HAL_GPIO_DeInit(GPIOE, GPIO_PIN_14);
    if ((adc345_clock_users > 0U) && (--adc345_clock_users == 0U))
    {
      __HAL_RCC_ADC345_CLK_DISABLE();
    }
  }
  else if (adcHandle->Instance == ADC5)
  {
    HAL_NVIC_DisableIRQ(DMA1_Channel5_IRQn);
    HAL_GPIO_DeInit(GPIOE, GPIO_PIN_8);
    if ((adc345_clock_users > 0U) && (--adc345_clock_users == 0U))
    {
      __HAL_RCC_ADC345_CLK_DISABLE();
    }
  }
}

uint8_t ADC_TestMapping(void)
{
  if ((ADC_TOTAL_SAMPLE_COUNT != 5U) ||
      (ADC1_BUFFER_SIZE != 1U) || (ADC2_BUFFER_SIZE != 1U) ||
      (ADC3_BUFFER_SIZE != 1U) || (ADC4_BUFFER_SIZE != 1U) ||
      (ADC5_BUFFER_SIZE != 1U))
  {
    return 0U;
  }

  if ((hadc1.Instance != ADC1) || (hadc2.Instance != ADC2) ||
      (hadc3.Instance != ADC3) || (hadc4.Instance != ADC4) ||
      (hadc5.Instance != ADC5))
  {
    return 0U;
  }

  if ((hadc1.Init.ScanConvMode != ADC_SCAN_DISABLE) ||
      (hadc2.Init.ScanConvMode != ADC_SCAN_DISABLE) ||
      (hadc3.Init.ScanConvMode != ADC_SCAN_DISABLE) ||
      (hadc4.Init.ScanConvMode != ADC_SCAN_DISABLE) ||
      (hadc5.Init.ScanConvMode != ADC_SCAN_DISABLE))
  {
    return 0U;
  }

  if ((hadc1.Init.NbrOfConversion != 1U) ||
      (hadc2.Init.NbrOfConversion != 1U) ||
      (hadc3.Init.NbrOfConversion != 1U) ||
      (hadc4.Init.NbrOfConversion != 1U) ||
      (hadc5.Init.NbrOfConversion != 1U))
  {
    return 0U;
  }

  if ((hadc1.Init.ExternalTrigConv != ADC_EXTERNALTRIG_HRTIM_TRG1) ||
      (hadc2.Init.ExternalTrigConv != ADC_EXTERNALTRIG_HRTIM_TRG1) ||
      (hadc3.Init.ExternalTrigConv != ADC_EXTERNALTRIG_HRTIM_TRG1) ||
      (hadc4.Init.ExternalTrigConv != ADC_EXTERNALTRIG_HRTIM_TRG1) ||
      (hadc5.Init.ExternalTrigConv != ADC_EXTERNALTRIG_HRTIM_TRG1))
  {
    return 0U;
  }

  return 1U;
}
