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

uint16_t adc1_value, adc1_offset = 0;
uint16_t adc2_value, adc2_offset = 0;
uint16_t adc3_value, adc3_offset = 0;
uint16_t adc4_value, adc4_offset = 0;
uint16_t adc5_value, adc5_offset = 0;

static uint32_t HAL_RCC_ADC12_CLK_ENABLED = 0;
static uint32_t HAL_RCC_ADC345_CLK_ENABLED = 0;

static void ADC12_PeriphClockConfig(void)
{
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC12;
  PeriphClkInit.Adc12ClockSelection = RCC_ADC12CLKSOURCE_SYSCLK;

  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }

  HAL_RCC_ADC12_CLK_ENABLED++;
  if (HAL_RCC_ADC12_CLK_ENABLED == 1)
  {
    __HAL_RCC_ADC12_CLK_ENABLE();
  }
}

static void ADC345_PeriphClockConfig(void)
{
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC345;
  PeriphClkInit.Adc345ClockSelection = RCC_ADC345CLKSOURCE_SYSCLK;

  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }

  HAL_RCC_ADC345_CLK_ENABLED++;
  if (HAL_RCC_ADC345_CLK_ENABLED == 1)
  {
    __HAL_RCC_ADC345_CLK_ENABLE();
  }
}

static void ADC_DMA_Config(ADC_HandleTypeDef *adcHandle,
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

  __HAL_LINKDMA(adcHandle, DMA_Handle, *hdma);

  HAL_NVIC_SetPriority(irq, 0, 0);
  HAL_NVIC_EnableIRQ(irq);
}

void MX_ADC1_Init(void)
{
  ADC_ChannelConfTypeDef sConfig = {0};

  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.GainCompensation = 0;
  hadc1.Init.ScanConvMode = ADC_SCAN_DISABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  hadc1.Init.LowPowerAutoWait = DISABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.NbrOfConversion = 1;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConv = ADC_EXTERNALTRIG_T6_TRGO;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_RISING;
  hadc1.Init.DMAContinuousRequests = ENABLE;
  hadc1.Init.Overrun = ADC_OVR_DATA_PRESERVED;
  hadc1.Init.OversamplingMode = DISABLE;

  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  sConfig.Channel = ADC_CHANNEL_3;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_12CYCLES_5;
  sConfig.SingleDiff = ADC_SINGLE_ENDED;
  sConfig.OffsetNumber = ADC_OFFSET_NONE;
  sConfig.Offset = 0;

  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  if (HAL_ADCEx_Calibration_Start(&hadc1, ADC_SINGLE_ENDED) != HAL_OK)
  {
    Error_Handler();
  }
}

void MX_ADC2_Init(void)
{
  ADC_ChannelConfTypeDef sConfig = {0};

  hadc2.Instance = ADC2;
  hadc2.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
  hadc2.Init.Resolution = ADC_RESOLUTION_12B;
  hadc2.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc2.Init.GainCompensation = 0;
  hadc2.Init.ScanConvMode = ADC_SCAN_DISABLE;
  hadc2.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  hadc2.Init.LowPowerAutoWait = DISABLE;
  hadc2.Init.ContinuousConvMode = DISABLE;
  hadc2.Init.NbrOfConversion = 1;
  hadc2.Init.DiscontinuousConvMode = DISABLE;
  hadc2.Init.ExternalTrigConv = ADC_EXTERNALTRIG_T6_TRGO;
  hadc2.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_RISING;
  hadc2.Init.DMAContinuousRequests = ENABLE;
  hadc2.Init.Overrun = ADC_OVR_DATA_PRESERVED;

  if (HAL_ADC_Init(&hadc2) != HAL_OK)
  {
    Error_Handler();
  }

  sConfig.Channel = ADC_CHANNEL_17;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_12CYCLES_5;
  sConfig.SingleDiff = ADC_SINGLE_ENDED;
  sConfig.OffsetNumber = ADC_OFFSET_NONE;
  sConfig.Offset = 0;

  if (HAL_ADC_ConfigChannel(&hadc2, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  if (HAL_ADCEx_Calibration_Start(&hadc2, ADC_SINGLE_ENDED) != HAL_OK)
  {
    Error_Handler();
  }
}

void MX_ADC3_Init(void)
{
  ADC_ChannelConfTypeDef sConfig = {0};

  hadc3.Instance = ADC3;
  hadc3.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
  hadc3.Init.Resolution = ADC_RESOLUTION_12B;
  hadc3.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc3.Init.GainCompensation = 0;
  hadc3.Init.ScanConvMode = ADC_SCAN_DISABLE;
  hadc3.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  hadc3.Init.LowPowerAutoWait = DISABLE;
  hadc3.Init.ContinuousConvMode = DISABLE;
  hadc3.Init.NbrOfConversion = 1;
  hadc3.Init.DiscontinuousConvMode = DISABLE;
  hadc3.Init.ExternalTrigConv = ADC_EXTERNALTRIG_T6_TRGO;
  hadc3.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_RISING;
  hadc3.Init.DMAContinuousRequests = ENABLE;
  hadc3.Init.Overrun = ADC_OVR_DATA_PRESERVED;

  if (HAL_ADC_Init(&hadc3) != HAL_OK)
  {
    Error_Handler();
  }

  sConfig.Channel = ADC_CHANNEL_2;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_12CYCLES_5;
  sConfig.SingleDiff = ADC_SINGLE_ENDED;
  sConfig.OffsetNumber = ADC_OFFSET_NONE;
  sConfig.Offset = 0;

  if (HAL_ADC_ConfigChannel(&hadc3, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  if (HAL_ADCEx_Calibration_Start(&hadc3, ADC_SINGLE_ENDED) != HAL_OK)
  {
    Error_Handler();
  }
}

void MX_ADC4_Init(void)
{
  ADC_ChannelConfTypeDef sConfig = {0};

  hadc4.Instance = ADC4;
  hadc4.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
  hadc4.Init.Resolution = ADC_RESOLUTION_12B;
  hadc4.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc4.Init.GainCompensation = 0;
  hadc4.Init.ScanConvMode = ADC_SCAN_DISABLE;
  hadc4.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  hadc4.Init.LowPowerAutoWait = DISABLE;
  hadc4.Init.ContinuousConvMode = DISABLE;
  hadc4.Init.NbrOfConversion = 1;
  hadc4.Init.DiscontinuousConvMode = DISABLE;
  hadc4.Init.ExternalTrigConv = ADC_EXTERNALTRIG_T6_TRGO;
  hadc4.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_RISING;
  hadc4.Init.DMAContinuousRequests = ENABLE;
  hadc4.Init.Overrun = ADC_OVR_DATA_PRESERVED;

  if (HAL_ADC_Init(&hadc4) != HAL_OK)
  {
    Error_Handler();
  }

  sConfig.Channel = ADC_CHANNEL_1;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_12CYCLES_5;
  sConfig.SingleDiff = ADC_SINGLE_ENDED;
  sConfig.OffsetNumber = ADC_OFFSET_NONE;
  sConfig.Offset = 0;

  if (HAL_ADC_ConfigChannel(&hadc4, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  if (HAL_ADCEx_Calibration_Start(&hadc4, ADC_SINGLE_ENDED) != HAL_OK)
  {
    Error_Handler();
  }
}

void MX_ADC5_Init(void)
{
  ADC_ChannelConfTypeDef sConfig = {0};

  hadc5.Instance = ADC5;
  hadc5.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
  hadc5.Init.Resolution = ADC_RESOLUTION_12B;
  hadc5.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc5.Init.GainCompensation = 0;
  hadc5.Init.ScanConvMode = ADC_SCAN_DISABLE;
  hadc5.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  hadc5.Init.LowPowerAutoWait = DISABLE;
  hadc5.Init.ContinuousConvMode = DISABLE;
  hadc5.Init.NbrOfConversion = 1;
  hadc5.Init.DiscontinuousConvMode = DISABLE;
  hadc5.Init.ExternalTrigConv = ADC_EXTERNALTRIG_T6_TRGO;
  hadc5.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_RISING;
  hadc5.Init.DMAContinuousRequests = ENABLE;
  hadc5.Init.Overrun = ADC_OVR_DATA_PRESERVED;
  hadc5.Init.OversamplingMode = DISABLE;

  if (HAL_ADC_Init(&hadc5) != HAL_OK)
  {
    Error_Handler();
  }

  sConfig.Channel = ADC_CHANNEL_6;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_12CYCLES_5;
  sConfig.SingleDiff = ADC_SINGLE_ENDED;
  sConfig.OffsetNumber = ADC_OFFSET_NONE;
  sConfig.Offset = 0;

  if (HAL_ADC_ConfigChannel(&hadc5, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  if (HAL_ADCEx_Calibration_Start(&hadc5, ADC_SINGLE_ENDED) != HAL_OK)
  {
    Error_Handler();
  }
}

void DMA1_Channel1_IRQHandler(void)
{
  HAL_DMA_IRQHandler(&hdma_adc1);
}

void DMA1_Channel2_IRQHandler(void)
{
  HAL_DMA_IRQHandler(&hdma_adc2);
}

void DMA1_Channel3_IRQHandler(void)
{
  HAL_DMA_IRQHandler(&hdma_adc3);
}

void DMA1_Channel4_IRQHandler(void)
{
  HAL_DMA_IRQHandler(&hdma_adc4);
}

void DMA1_Channel5_IRQHandler(void)
{
  HAL_DMA_IRQHandler(&hdma_adc5);
}

void HAL_ADC_MspInit(ADC_HandleTypeDef* adcHandle)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  if (adcHandle->Instance == ADC1)
  {
    ADC12_PeriphClockConfig();

    __HAL_RCC_GPIOA_CLK_ENABLE();
    GPIO_InitStruct.Pin = GPIO_PIN_2;
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    ADC_DMA_Config(adcHandle, &hdma_adc1, DMA1_Channel1, DMA_REQUEST_ADC1, DMA1_Channel1_IRQn);
  }
  else if (adcHandle->Instance == ADC2)
  {
    ADC12_PeriphClockConfig();

    __HAL_RCC_GPIOA_CLK_ENABLE();
    GPIO_InitStruct.Pin = GPIO_PIN_4;
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    ADC_DMA_Config(adcHandle, &hdma_adc2, DMA1_Channel2, DMA_REQUEST_ADC2, DMA1_Channel2_IRQn);
  }
  else if (adcHandle->Instance == ADC3)
  {
    ADC345_PeriphClockConfig();

    __HAL_RCC_GPIOE_CLK_ENABLE();
    GPIO_InitStruct.Pin = GPIO_PIN_9;
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

    ADC_DMA_Config(adcHandle, &hdma_adc3, DMA1_Channel3, DMA_REQUEST_ADC3, DMA1_Channel3_IRQn);
  }
  else if (adcHandle->Instance == ADC4)
  {
    ADC345_PeriphClockConfig();

    __HAL_RCC_GPIOE_CLK_ENABLE();
    GPIO_InitStruct.Pin = GPIO_PIN_14;
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

    ADC_DMA_Config(adcHandle, &hdma_adc4, DMA1_Channel4, DMA_REQUEST_ADC4, DMA1_Channel4_IRQn);
  }
  else if (adcHandle->Instance == ADC5)
  {
    ADC345_PeriphClockConfig();

    __HAL_RCC_GPIOE_CLK_ENABLE();
    GPIO_InitStruct.Pin = GPIO_PIN_8;
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

    ADC_DMA_Config(adcHandle, &hdma_adc5, DMA1_Channel5, DMA_REQUEST_ADC5, DMA1_Channel5_IRQn);
  }
}

void HAL_ADC_MspDeInit(ADC_HandleTypeDef* adcHandle)
{
  if (adcHandle->Instance == ADC1)
  {
    if (adcHandle->DMA_Handle != NULL)
    {
      HAL_DMA_DeInit(adcHandle->DMA_Handle);
    }
    HAL_NVIC_DisableIRQ(DMA1_Channel1_IRQn);
    HAL_GPIO_DeInit(GPIOA, GPIO_PIN_2);

    if (HAL_RCC_ADC12_CLK_ENABLED > 0U)
    {
      HAL_RCC_ADC12_CLK_ENABLED--;
      if (HAL_RCC_ADC12_CLK_ENABLED == 0U)
      {
        __HAL_RCC_ADC12_CLK_DISABLE();
      }
    }
  }
  else if (adcHandle->Instance == ADC2)
  {
    if (adcHandle->DMA_Handle != NULL)
    {
      HAL_DMA_DeInit(adcHandle->DMA_Handle);
    }
    HAL_NVIC_DisableIRQ(DMA1_Channel2_IRQn);
    HAL_GPIO_DeInit(GPIOA, GPIO_PIN_4);

    if (HAL_RCC_ADC12_CLK_ENABLED > 0U)
    {
      HAL_RCC_ADC12_CLK_ENABLED--;
      if (HAL_RCC_ADC12_CLK_ENABLED == 0U)
      {
        __HAL_RCC_ADC12_CLK_DISABLE();
      }
    }
  }
  else if (adcHandle->Instance == ADC3)
  {
    if (adcHandle->DMA_Handle != NULL)
    {
      HAL_DMA_DeInit(adcHandle->DMA_Handle);
    }
    HAL_NVIC_DisableIRQ(DMA1_Channel3_IRQn);
    HAL_GPIO_DeInit(GPIOE, GPIO_PIN_9);

    if (HAL_RCC_ADC345_CLK_ENABLED > 0U)
    {
      HAL_RCC_ADC345_CLK_ENABLED--;
      if (HAL_RCC_ADC345_CLK_ENABLED == 0U)
      {
        __HAL_RCC_ADC345_CLK_DISABLE();
      }
    }
  }
  else if (adcHandle->Instance == ADC4)
  {
    if (adcHandle->DMA_Handle != NULL)
    {
      HAL_DMA_DeInit(adcHandle->DMA_Handle);
    }
    HAL_NVIC_DisableIRQ(DMA1_Channel4_IRQn);
    HAL_GPIO_DeInit(GPIOE, GPIO_PIN_14);

    if (HAL_RCC_ADC345_CLK_ENABLED > 0U)
    {
      HAL_RCC_ADC345_CLK_ENABLED--;
      if (HAL_RCC_ADC345_CLK_ENABLED == 0U)
      {
        __HAL_RCC_ADC345_CLK_DISABLE();
      }
    }
  }
  else if (adcHandle->Instance == ADC5)
  {
    if (adcHandle->DMA_Handle != NULL)
    {
      HAL_DMA_DeInit(adcHandle->DMA_Handle);
    }
    HAL_NVIC_DisableIRQ(DMA1_Channel5_IRQn);
    HAL_GPIO_DeInit(GPIOE, GPIO_PIN_8);

    if (HAL_RCC_ADC345_CLK_ENABLED > 0U)
    {
      HAL_RCC_ADC345_CLK_ENABLED--;
      if (HAL_RCC_ADC345_CLK_ENABLED == 0U)
      {
        __HAL_RCC_ADC345_CLK_DISABLE();
      }
    }
  }
}

void ADC_calibrate_current_offset(void)
{
  uint32_t sum1 = 0, sum2 = 0, sum3 = 0, sum4 = 0, sum5 = 0;

  for (int i = 0; i < 100; i++)
  {
    sum1 += HAL_ADC_GetValue(&hadc1);
    sum2 += HAL_ADC_GetValue(&hadc2);
    sum3 += HAL_ADC_GetValue(&hadc3);
    sum4 += HAL_ADC_GetValue(&hadc4);
    sum5 += HAL_ADC_GetValue(&hadc5);
    HAL_Delay(1);
  }

  adc1_offset = (uint16_t)(sum1 / 100U);
  adc2_offset = (uint16_t)(sum2 / 100U);
  adc3_offset = (uint16_t)(sum3 / 100U);
  adc4_offset = (uint16_t)(sum4 / 100U);
  adc5_offset = (uint16_t)(sum5 / 100U);
}
