/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    adc.c
  * @brief   This file provides code for the configuration
  *          of the ADC instances.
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
/* Includes ------------------------------------------------------------------*/
#include "adc.h"

/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

// 在文件开头定义这些变量
ADC_HandleTypeDef hadc1;
ADC_HandleTypeDef hadc2;
ADC_HandleTypeDef hadc3;
ADC_HandleTypeDef hadc4;
ADC_HandleTypeDef hadc5;

uint16_t adc1_value, adc1_offset=0;
uint16_t adc2_value, adc2_offset=0;
uint16_t adc3_value, adc3_offset=0;
uint16_t adc4_value, adc4_offset=0;
uint16_t adc5_value, adc5_offset=0;



/**
  * @brief ADC1 Initialization Function
  * @param None
  * @retval None
  */
void MX_ADC1_Init(void) 
{ 
  ADC_MultiModeTypeDef multimode = {0}; 
  ADC_ChannelConfTypeDef sConfig = {0}; 

  hadc1.Instance = ADC1; 
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV2; 
  hadc1.Init.Resolution = ADC_RESOLUTION_12B; 
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT; 
  hadc1.Init.GainCompensation = 0; 
  hadc1.Init.ScanConvMode = ADC_SCAN_DISABLE; 
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV; 
  hadc1.Init.LowPowerAutoWait = DISABLE; 
  hadc1.Init.ContinuousConvMode = ENABLE; 
  hadc1.Init.NbrOfConversion = 1; 
  hadc1.Init.DiscontinuousConvMode = DISABLE; 
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START; 
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE; 
  hadc1.Init.DMAContinuousRequests = DISABLE; 
  hadc1.Init.Overrun = ADC_OVR_DATA_OVERWRITTEN; 
  
  // 启用过采样
	hadc1.Init.OversamplingMode = ENABLE;
	hadc1.Init.Oversampling.Ratio = ADC_OVERSAMPLING_RATIO_16;
	hadc1.Init.Oversampling.RightBitShift = ADC_RIGHTBITSHIFT_4;
	hadc1.Init.Oversampling.TriggeredMode = ADC_TRIGGEREDMODE_SINGLE_TRIGGER;
	hadc1.Init.Oversampling.OversamplingStopReset = ADC_REGOVERSAMPLING_CONTINUED_MODE;
	  
  if (HAL_ADC_Init(&hadc1) != HAL_OK) 
  { 
    Error_Handler(); 
  } 

  multimode.Mode = ADC_MODE_INDEPENDENT; 

  sConfig.Channel = ADC_CHANNEL_3; 
  sConfig.Rank = ADC_REGULAR_RANK_1; 
  // 增加采样时间
  sConfig.SamplingTime = ADC_SAMPLETIME_247CYCLES_5; 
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
  if (HAL_ADC_Start(&hadc1) != HAL_OK) 
  { 
    Error_Handler(); 
  } 
  if (HAL_ADC_PollForConversion(&hadc1, 2) != HAL_OK) 
  { 
    Error_Handler(); 
  } 
}

/**
  * @brief ADC2 Initialization Function
  * @param None
  * @retval None
  */
void MX_ADC2_Init(void) 
{ 
  ADC_MultiModeTypeDef multimode = {0}; 
  ADC_ChannelConfTypeDef sConfig = {0}; 

  hadc2.Instance = ADC2; 
  hadc2.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV2; 
  hadc2.Init.Resolution = ADC_RESOLUTION_12B; 
  hadc2.Init.DataAlign = ADC_DATAALIGN_RIGHT; 
  hadc2.Init.GainCompensation = 0; 
  hadc2.Init.ScanConvMode = ADC_SCAN_DISABLE; 
  hadc2.Init.EOCSelection = ADC_EOC_SINGLE_CONV; 
  hadc2.Init.LowPowerAutoWait = DISABLE; 
  hadc2.Init.ContinuousConvMode = ENABLE; 
  hadc2.Init.NbrOfConversion = 1; 
  hadc2.Init.DiscontinuousConvMode = DISABLE; 
  hadc2.Init.ExternalTrigConv = ADC_SOFTWARE_START; 
  hadc2.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE; 
  hadc2.Init.DMAContinuousRequests = DISABLE; 
  hadc2.Init.Overrun = ADC_OVR_DATA_OVERWRITTEN; 
  
  // 启用过采样
	hadc2.Init.OversamplingMode = ENABLE;
	hadc2.Init.Oversampling.Ratio = ADC_OVERSAMPLING_RATIO_16;
	hadc2.Init.Oversampling.RightBitShift = ADC_RIGHTBITSHIFT_4;
	hadc2.Init.Oversampling.TriggeredMode = ADC_TRIGGEREDMODE_SINGLE_TRIGGER;
	hadc2.Init.Oversampling.OversamplingStopReset = ADC_REGOVERSAMPLING_CONTINUED_MODE;
	  
  if (HAL_ADC_Init(&hadc2) != HAL_OK) 
  { 
    Error_Handler(); 
  } 

  multimode.Mode = ADC_MODE_INDEPENDENT; 

  sConfig.Channel = ADC_CHANNEL_17; 
  sConfig.Rank = ADC_REGULAR_RANK_1; 
  // 增加采样时间
  sConfig.SamplingTime = ADC_SAMPLETIME_247CYCLES_5; 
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
  if (HAL_ADC_Start(&hadc2) != HAL_OK) 
  { 
    Error_Handler(); 
  } 
  if (HAL_ADC_PollForConversion(&hadc2, 2) != HAL_OK) 
  { 
    Error_Handler(); 
  } 
}

/**
  * @brief ADC3 Initialization Function
  * @param None
  * @retval None
  */
void MX_ADC3_Init(void)
{
  ADC_MultiModeTypeDef multimode = {0};
  ADC_ChannelConfTypeDef sConfig = {0};

  hadc3.Instance = ADC3;
  hadc3.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV2;
  hadc3.Init.Resolution = ADC_RESOLUTION_12B;
  hadc3.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc3.Init.GainCompensation = 0;
  hadc3.Init.ScanConvMode = ADC_SCAN_DISABLE;
  hadc3.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  hadc3.Init.LowPowerAutoWait = DISABLE;
  hadc3.Init.ContinuousConvMode = ENABLE;
  hadc3.Init.NbrOfConversion = 1;
  hadc3.Init.DiscontinuousConvMode = DISABLE;
  hadc3.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc3.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc3.Init.DMAContinuousRequests = DISABLE;
  hadc3.Init.Overrun = ADC_OVR_DATA_OVERWRITTEN;
  hadc3.Init.OversamplingMode = DISABLE;
  if (HAL_ADC_Init(&hadc3) != HAL_OK)
  {
    Error_Handler();
  }

  multimode.Mode = ADC_MODE_INDEPENDENT;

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
  if (HAL_ADC_Start(&hadc3) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_ADC_PollForConversion(&hadc3, 2) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief ADC4 Initialization Function
  * @param None
  * @retval None
  */
void MX_ADC4_Init(void) 
{ 
  ADC_MultiModeTypeDef multimode = {0}; 
  ADC_ChannelConfTypeDef sConfig = {0}; 

  hadc4.Instance = ADC4; 
  hadc4.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV2; 
  hadc4.Init.Resolution = ADC_RESOLUTION_12B; 
  hadc4.Init.DataAlign = ADC_DATAALIGN_RIGHT; 
  hadc4.Init.GainCompensation = 0; 
  hadc4.Init.ScanConvMode = ADC_SCAN_DISABLE; 
  hadc4.Init.EOCSelection = ADC_EOC_SINGLE_CONV; 
  hadc4.Init.LowPowerAutoWait = DISABLE; 
  hadc4.Init.ContinuousConvMode = ENABLE; 
  hadc4.Init.NbrOfConversion = 1; 
  hadc4.Init.DiscontinuousConvMode = DISABLE; 
  hadc4.Init.ExternalTrigConv = ADC_SOFTWARE_START; 
  hadc4.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE; 
  hadc4.Init.DMAContinuousRequests = DISABLE; 
  hadc4.Init.Overrun = ADC_OVR_DATA_OVERWRITTEN; 
  
  // 启用过采样
	hadc4.Init.OversamplingMode = ENABLE;
	hadc4.Init.Oversampling.Ratio = ADC_OVERSAMPLING_RATIO_16;
	hadc4.Init.Oversampling.RightBitShift = ADC_RIGHTBITSHIFT_4;
	hadc4.Init.Oversampling.TriggeredMode = ADC_TRIGGEREDMODE_SINGLE_TRIGGER;
	hadc4.Init.Oversampling.OversamplingStopReset = ADC_REGOVERSAMPLING_CONTINUED_MODE;
	  
  if (HAL_ADC_Init(&hadc4) != HAL_OK) 
  { 
    Error_Handler(); 
  } 

  multimode.Mode = ADC_MODE_INDEPENDENT; 

  sConfig.Channel = ADC_CHANNEL_1; 
  sConfig.Rank = ADC_REGULAR_RANK_1; 
  // 增加采样时间
  sConfig.SamplingTime = ADC_SAMPLETIME_247CYCLES_5; 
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
  if (HAL_ADC_Start(&hadc4) != HAL_OK) 
  { 
    Error_Handler(); 
  } 
  if (HAL_ADC_PollForConversion(&hadc4, 2) != HAL_OK) 
  { 
    Error_Handler(); 
  } 
}

/**
  * @brief ADC5 初始化
  * @param 不支持硬件过采样和数学加速器
  * @retval 无
  */
void MX_ADC5_Init(void) 
{ 
  ADC_MultiModeTypeDef multimode = {0}; 
  ADC_ChannelConfTypeDef sConfig = {0}; 

  hadc5.Instance = ADC5; 
  hadc5.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV2; 
  hadc5.Init.Resolution = ADC_RESOLUTION_12B; 
  hadc5.Init.DataAlign = ADC_DATAALIGN_RIGHT; 
  hadc5.Init.GainCompensation = 0; 
  hadc5.Init.ScanConvMode = ADC_SCAN_DISABLE; 
  hadc5.Init.EOCSelection = ADC_EOC_SINGLE_CONV; 
  hadc5.Init.LowPowerAutoWait = DISABLE; 
  hadc5.Init.ContinuousConvMode = ENABLE; 
  hadc5.Init.NbrOfConversion = 1; 
  hadc5.Init.DiscontinuousConvMode = DISABLE; 
  hadc5.Init.ExternalTrigConv = ADC_SOFTWARE_START; 
  hadc5.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE; 
  hadc5.Init.DMAContinuousRequests = DISABLE; 
  hadc5.Init.Overrun = ADC_OVR_DATA_OVERWRITTEN; 
  
  // 启用过采样
	hadc5.Init.OversamplingMode = ENABLE;
	hadc5.Init.Oversampling.Ratio = ADC_OVERSAMPLING_RATIO_16;
	hadc5.Init.Oversampling.RightBitShift = ADC_RIGHTBITSHIFT_4;
	hadc5.Init.Oversampling.TriggeredMode = ADC_TRIGGEREDMODE_SINGLE_TRIGGER;
	hadc5.Init.Oversampling.OversamplingStopReset = ADC_REGOVERSAMPLING_CONTINUED_MODE;
	  
  if (HAL_ADC_Init(&hadc5) != HAL_OK) 
  { 
    Error_Handler(); 
  } 

  multimode.Mode = ADC_MODE_INDEPENDENT; 

  sConfig.Channel = ADC_CHANNEL_1; 
  sConfig.Rank = ADC_REGULAR_RANK_1; 
  // 增加采样时间
  sConfig.SamplingTime = ADC_SAMPLETIME_247CYCLES_5; 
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
  if (HAL_ADC_Start(&hadc5) != HAL_OK) 
  { 
    Error_Handler(); 
  } 
  if (HAL_ADC_PollForConversion(&hadc5, 2) != HAL_OK) 
  { 
    Error_Handler(); 
  } 
}

static uint32_t HAL_RCC_ADC12_CLK_ENABLED=0;
static uint32_t HAL_RCC_ADC345_CLK_ENABLED=0;

void HAL_ADC_MspInit(ADC_HandleTypeDef* adcHandle)
{

  GPIO_InitTypeDef GPIO_InitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};
  if(adcHandle->Instance==ADC1)
  {
  /** Initializes the peripherals clocks
  */
    PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC12;
    PeriphClkInit.Adc12ClockSelection = RCC_ADC12CLKSOURCE_SYSCLK;
    if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
    {
      Error_Handler();
    }

    /* ADC1 clock enable */
    HAL_RCC_ADC12_CLK_ENABLED++;
    if(HAL_RCC_ADC12_CLK_ENABLED==1){
      __HAL_RCC_ADC12_CLK_ENABLE();
    }

    __HAL_RCC_GPIOA_CLK_ENABLE();
    /**ADC1 GPIO Configuration
    PA2     ------> ADC1_IN3
    */
    GPIO_InitStruct.Pin = GPIO_PIN_3;
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
  }
  else if(adcHandle->Instance==ADC2)
  {
  /** Initializes the peripherals clocks
  */
    PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC12;
    PeriphClkInit.Adc12ClockSelection = RCC_ADC12CLKSOURCE_SYSCLK;
    if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
    {
      Error_Handler();
    }

    /* ADC2 clock enable */
    HAL_RCC_ADC12_CLK_ENABLED++;
    if(HAL_RCC_ADC12_CLK_ENABLED==1){
      __HAL_RCC_ADC12_CLK_ENABLE();
    }

    __HAL_RCC_GPIOA_CLK_ENABLE();
    /**ADC2 GPIO Configuration
    PA4     ------> ADC2_IN17
    */
    GPIO_InitStruct.Pin = GPIO_PIN_4;
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
  }
  else if(adcHandle->Instance==ADC3)
  {
  /** Initializes the peripherals clocks
  */
    PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC345;
    PeriphClkInit.Adc345ClockSelection = RCC_ADC345CLKSOURCE_SYSCLK;
    if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
    {
      Error_Handler();
    }

    /* ADC3 clock enable */
    HAL_RCC_ADC345_CLK_ENABLED++;
    if(HAL_RCC_ADC345_CLK_ENABLED==1){
      __HAL_RCC_ADC345_CLK_ENABLE();
    }

    __HAL_RCC_GPIOE_CLK_ENABLE();
    /**ADC3 GPIO Configuration
    PE9     ------> ADC3_IN2
    */
    GPIO_InitStruct.Pin = GPIO_PIN_9;
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);
  }
  else if(adcHandle->Instance==ADC4)
  {
  /** Initializes the peripherals clocks
  */
    PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC345;
    PeriphClkInit.Adc345ClockSelection = RCC_ADC345CLKSOURCE_SYSCLK;
    if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
    {
      Error_Handler();
    }

    /* ADC4 clock enable */
    HAL_RCC_ADC345_CLK_ENABLED++;
    if(HAL_RCC_ADC345_CLK_ENABLED==1){
      __HAL_RCC_ADC345_CLK_ENABLE();
    }

    __HAL_RCC_GPIOE_CLK_ENABLE();
    /**ADC4 GPIO Configuration
    PE14     ------> ADC4_IN1
    */
    GPIO_InitStruct.Pin = GPIO_PIN_14;
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);
  }
  else if(adcHandle->Instance==ADC5)
  {
    PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC345;
    PeriphClkInit.Adc345ClockSelection = RCC_ADC345CLKSOURCE_SYSCLK;
    if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
    {
      Error_Handler();
    }

    /* ADC5 clock enable */
    HAL_RCC_ADC345_CLK_ENABLED++;
    if(HAL_RCC_ADC345_CLK_ENABLED==1){
      __HAL_RCC_ADC345_CLK_ENABLE();
    }

    __HAL_RCC_GPIOE_CLK_ENABLE();
    /**ADC5 GPIO Configuration
    PE8     ------> ADC5_IN6
    */
    GPIO_InitStruct.Pin = GPIO_PIN_8;
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);
  }
}

void HAL_ADC_MspDeInit(ADC_HandleTypeDef* adcHandle)
{
  if(adcHandle->Instance==ADC1)
  {
    /* Peripheral clock disable */
    HAL_RCC_ADC12_CLK_ENABLED--;
    if(HAL_RCC_ADC12_CLK_ENABLED==0){
      __HAL_RCC_ADC12_CLK_DISABLE();
    }

    /**ADC1 GPIO Configuration
    PA2     ------> ADC1_IN3
    */
    HAL_GPIO_DeInit(GPIOA, GPIO_PIN_2);
  }
  else if(adcHandle->Instance==ADC2)
  {
    /* Peripheral clock disable */
    HAL_RCC_ADC12_CLK_ENABLED--;
    if(HAL_RCC_ADC12_CLK_ENABLED==0){
      __HAL_RCC_ADC12_CLK_DISABLE();
    }

    /**ADC2 GPIO Configuration
    PA4     ------> ADC2_IN17
    */
    HAL_GPIO_DeInit(GPIOA, GPIO_PIN_1);
  }
  else if(adcHandle->Instance==ADC3)
  {
    /* Peripheral clock disable */
    HAL_RCC_ADC345_CLK_ENABLED--;
    if(HAL_RCC_ADC345_CLK_ENABLED==0){
      __HAL_RCC_ADC345_CLK_DISABLE();
    }

    /**ADC3 GPIO Configuration
    PE9     ------> ADC3_IN2
    */
    HAL_GPIO_DeInit(GPIOE, GPIO_PIN_9);
  }
  else if(adcHandle->Instance==ADC4)
  {
    /* Peripheral clock disable */
    HAL_RCC_ADC345_CLK_ENABLED--;
    if(HAL_RCC_ADC345_CLK_ENABLED==0){
      __HAL_RCC_ADC345_CLK_DISABLE();
    }

    /**ADC4 GPIO Configuration
    PE14     ------> ADC4_IN1
    */
    HAL_GPIO_DeInit(GPIOE, GPIO_PIN_14);

  }
  else if(adcHandle->Instance==ADC5)
  {
    /* Peripheral clock disable */
    HAL_RCC_ADC345_CLK_ENABLED--;
    if(HAL_RCC_ADC345_CLK_ENABLED==0){
      __HAL_RCC_ADC345_CLK_DISABLE();
    }

    /**ADC5 GPIO Configuration
    PE8     ------> ADC5_IN6
    */
    HAL_GPIO_DeInit(GPIOE, GPIO_PIN_8);
  }
}

void ADC_calibrate_current_offset(void) 
{
    // 确保电机不转动
    uint32_t sum1 = 0, sum2 = 0;
    for(int i=0; i<100; i++) 
	{
        sum1 += HAL_ADC_GetValue(&hadc1);
        sum2 += HAL_ADC_GetValue(&hadc2);
        HAL_Delay(1);
    }
    adc1_offset = sum1 / 100;
    adc2_offset = sum2 / 100;
}
