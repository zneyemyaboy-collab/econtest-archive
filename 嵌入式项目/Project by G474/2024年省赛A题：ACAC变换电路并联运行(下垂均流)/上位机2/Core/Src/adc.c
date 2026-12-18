/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    adc.c
  * @brief   ADC配置文件
  *          - ADC1: DMA模式，用于FOC电流采样(TIM6/TRGO触发)
  *          - ADC2/3/4/5: 轮询模式，用于辅助信号采集
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "adc.h"

/*============================================================================
 * ADC句柄和DMA句柄定义
 *============================================================================*/
ADC_HandleTypeDef hadc1;    /* ADC1 - FOC电流采样(DMA模式) */
ADC_HandleTypeDef hadc2;    /* ADC2 - 辅助采样 */
ADC_HandleTypeDef hadc3;    /* ADC3 - 辅助采样 */
ADC_HandleTypeDef hadc4;    /* ADC4 - 辅助采样 */
ADC_HandleTypeDef hadc5;    /* ADC5 - 辅助采样 */
DMA_HandleTypeDef hdma_adc1;  /* ADC1关联的DMA句柄 */
DMA_HandleTypeDef hdma_adc2;  /* ADC2关联的DMA句柄 */
DMA_HandleTypeDef hdma_adc3;  /* ADC3关联的DMA句柄 */
DMA_HandleTypeDef hdma_adc4;  /* ADC4关联的DMA句柄 */

#define ADC_OFFSET_SAMPLE_COUNT          256U
#define ADC_OFFSET_SETTLE_TIME_MS         50U
#define ADC_OFFSET_SAMPLE_INTERVAL_MS      1U
#define ADC_OFFSET_DEFAULT_COUNTS       2048U
#define ADC_OFFSET_VALID_MIN_COUNTS     1024U
#define ADC_OFFSET_VALID_MAX_COUNTS     3072U
#define ADC_OFFSET_MAX_SPAN_COUNTS       200U
#define ADC_12BIT_MASK                 0x0FFFU

/* ---- 单通道校准原语参数 ---- */
#define ADC_CAL_RETRY_COUNT                3U   /* 单通道校准失败重试次数 */
#define ADC_CAL_CLIP_GUARD                 8U   /* 贴轨削顶判定保护带(counts) */
#define ADC_CAL_LINE_PERIOD_MS            20U   /* 工频周期，50Hz=20ms */
#if (ADC_CAL_LINE_PERIOD_MS % ADC_OFFSET_SAMPLE_INTERVAL_MS) != 0
#error "采样间隔必须能整除工频周期，否则采样窗无法对齐整数个周期"
#endif

/*============================================================================
 * ADC采样值和偏置存储
 *============================================================================*/
uint16_t adc1_value, adc1_offset = ADC_OFFSET_DEFAULT_COUNTS;
uint16_t adc2_value, adc2_offset = 0;
uint16_t adc3_value, adc3_offset = ADC_OFFSET_DEFAULT_COUNTS;
uint16_t adc4_value, adc4_offset = 0;
uint16_t adc5_value, adc5_offset = 0;
uint8_t adc_offset_calibration_ok = 0U;
uint32_t adc_offset_fail_mask = 0xFFFFFFFFU;   /* 失败通道位掩码: bit0=uo bit1=I bit2=ui */

/*============================================================================
 * ADC时钟计数(用于多ADC共享时钟)
 *============================================================================*/
static uint32_t HAL_RCC_ADC12_CLK_ENABLED = 0;
static uint32_t HAL_RCC_ADC345_CLK_ENABLED = 0;

/*============================================================================
 * ADC1初始化 (DMA模式 - 主ADC)
 * 功能: 用于FOC控制中的电流/电压采样
 * 触发源: TIM6_TRGO 或 TIM2_TRGO
 *============================================================================*/
/**
  * @brief  初始化ADC1为DMA扫描模式
  * @note   配置3个通道: CH3(PA2), CH4(PA3), CH7(PA1)
  * @retval None
  */
void MX_ADC1_Init(void)
{
  ADC_MultiModeTypeDef multimode = {0};
  ADC_ChannelConfTypeDef sConfig = {0};

  /* ADC1基础配置 */
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;    /* ADC时钟 = PCLK4 / 4 */
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;                  /* 12位分辨率 */
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;                /* 右对齐 */
  hadc1.Init.GainCompensation = 0;
  hadc1.Init.ScanConvMode = ADC_SCAN_DISABLE;                  /* 扫描模式禁用 */
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;             /* 每个通道单独EOC */
  hadc1.Init.LowPowerAutoWait = DISABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;                   /* 关闭连续转换 */
  hadc1.Init.NbrOfConversion = 1;                            /* 3个转换通道 */
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConv = ADC_EXTERNALTRIG_T6_TRGO;    /* TIM6触发 */
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_RISING;
  hadc1.Init.DMAContinuousRequests = ENABLE;                 /* DMA连续请求 */
  hadc1.Init.Overrun = ADC_OVR_DATA_PRESERVED;               /* 数据保留 */
  hadc1.Init.OversamplingMode = DISABLE;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }
	multimode.Mode = ADC_MODE_INDEPENDENT;
	HAL_ADCEx_MultiModeConfigChannel(&hadc1, &multimode);
  
  /* 通道1配置 - PA2 (ADC1_IN3) */
  sConfig.Channel = ADC_CHANNEL_3;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_2CYCLES_5;           /* 12.5周期采样时间 */
  sConfig.SingleDiff = ADC_SINGLE_ENDED;
  sConfig.OffsetNumber = ADC_OFFSET_NONE;
  sConfig.Offset = 0;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  HAL_ADCEx_Calibration_Start(&hadc1, ADC_SINGLE_ENDED);
}

/*============================================================================
 * ADC2初始化 (轮询模式 - 内部温度传感器)
 * 功能: 采样ADC2通道17(内部传感器)
 *============================================================================*/
/**
  * @brief  初始化ADC2为轮询模式(过采样)
  * @note   使用16倍过采样，内部通道17
  * @retval None
  */
void MX_ADC2_Init(void)
{
  ADC_MultiModeTypeDef multimode = {0};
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
  hadc2.Init.Overrun = DISABLE;

  if (HAL_ADC_Init(&hadc2) != HAL_OK)
  {
    Error_Handler();
  }

  multimode.Mode = ADC_MODE_INDEPENDENT;

  sConfig.Channel = ADC_CHANNEL_17;                           
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_2CYCLES_5;          
  sConfig.SingleDiff = ADC_SINGLE_ENDED;
  sConfig.OffsetNumber = ADC_OFFSET_NONE;
  sConfig.Offset = 0;
  if (HAL_ADC_ConfigChannel(&hadc2, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /* 启动校准和转换 */
  HAL_ADCEx_Calibration_Start(&hadc2, ADC_SINGLE_ENDED);
}

/*============================================================================
 * ADC3初始化 (轮询模式)
 * 功能: 采样PE9 (ADC3_IN2)
 *============================================================================*/
/**
  * @brief  初始化ADC3为轮询模式
  * @retval None
  */
void MX_ADC3_Init(void)
{
  ADC_MultiModeTypeDef multimode = {0};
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
  hadc3.Init.Overrun = DISABLE;
  
  if (HAL_ADC_Init(&hadc3) != HAL_OK)
  {
    Error_Handler();
  }

  multimode.Mode = ADC_MODE_INDEPENDENT;

  sConfig.Channel = ADC_CHANNEL_2;                            /* PE9 */
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_2CYCLES_5;
  sConfig.SingleDiff = ADC_SINGLE_ENDED;
  sConfig.OffsetNumber = ADC_OFFSET_NONE;
  sConfig.Offset = 0;
  if (HAL_ADC_ConfigChannel(&hadc3, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  HAL_ADCEx_Calibration_Start(&hadc3, ADC_SINGLE_ENDED);
}

/*============================================================================
 * ADC4初始化 (轮询模式 - 过采样)
 * 功能: 采样PE14 (ADC4_IN1)
 *============================================================================*/
/**
  * @brief  初始化ADC4为轮询模式(过采样)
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
  hadc4.Init.ExternalTrigConv = ADC_EXTERNALTRIG_T6_TRGO;
  hadc4.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_RISING;
  hadc4.Init.DMAContinuousRequests = ENABLE;
  hadc4.Init.Overrun = DISABLE;

  if (HAL_ADC_Init(&hadc4) != HAL_OK)
  {
    Error_Handler();
  }

  multimode.Mode = ADC_MODE_INDEPENDENT;

  sConfig.Channel = ADC_CHANNEL_1;                            /* PE14 */
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_2CYCLES_5;
  sConfig.SingleDiff = ADC_SINGLE_ENDED;
  sConfig.OffsetNumber = ADC_OFFSET_NONE;
  sConfig.Offset = 0;
  if (HAL_ADC_ConfigChannel(&hadc4, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  HAL_ADCEx_Calibration_Start(&hadc4, ADC_SINGLE_ENDED);
}

/*============================================================================
 * ADC5初始化 (轮询模式 - 过采样)
 * 功能: 采样PE8 (ADC5_IN6)
 *============================================================================*/
/**
  * @brief  初始化ADC5为轮询模式(过采样)
  * @retval None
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

  /* 16倍过采样配置 */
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

  sConfig.Channel = ADC_CHANNEL_6;                            /* PE8 */
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_247CYCLES_5;
  sConfig.SingleDiff = ADC_SINGLE_ENDED;
  sConfig.OffsetNumber = ADC_OFFSET_NONE;
  sConfig.Offset = 0;
  if (HAL_ADC_ConfigChannel(&hadc5, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  HAL_ADCEx_Calibration_Start(&hadc5, ADC_SINGLE_ENDED);
  HAL_ADC_Start(&hadc5);
}

/*============================================================================
 * DMA中断处理函数
 *============================================================================*/
/**
  * @brief  DMA1 Channel1中断处理(ADC1 DMA传输完成)
  */
void DMA1_Channel1_IRQHandler(void)
{
  HAL_DMA_IRQHandler(&hdma_adc1);
}

/**
  * @brief  DMA1 Channel2中断处理(ADC2 DMA传输完成)
  */
void DMA1_Channel2_IRQHandler(void)
{
  HAL_DMA_IRQHandler(&hdma_adc2);
}

/**
  * @brief  DMA1 Channel2中断处理(ADC2 DMA传输完成)
  */
void DMA1_Channel3_IRQHandler(void)
{
  HAL_DMA_IRQHandler(&hdma_adc3);
}


/*============================================================================
 * MSP初始化/反初始化函数
 *============================================================================*/

/**
  * @brief  ADC MSP初始化
  */
void HAL_ADC_MspInit(ADC_HandleTypeDef* adcHandle)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /* ADC1 MSP初始化 - 配置GPIO和DMA */
  if (adcHandle->Instance == ADC1)
  {
    /* ADC时钟配置 - 使用SYSCLK */
    PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC12;
    PeriphClkInit.Adc12ClockSelection = RCC_ADC12CLKSOURCE_SYSCLK;
	  
    if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
    {
      Error_Handler();
    }
	
    /* 使能ADC1时钟 */
    __HAL_RCC_ADC12_CLK_ENABLE();

    __HAL_RCC_GPIOA_CLK_ENABLE();
 
    GPIO_InitStruct.Pin = GPIO_PIN_2;                        /* PA2 */
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    /* DMA配置 - 32位传输，循环模式 */
    hdma_adc1.Instance = DMA1_Channel1;
    hdma_adc1.Init.Request = DMA_REQUEST_ADC1;
    hdma_adc1.Init.Direction = DMA_PERIPH_TO_MEMORY;
    hdma_adc1.Init.PeriphInc = DMA_PINC_DISABLE;
    hdma_adc1.Init.MemInc = DMA_MINC_ENABLE;
    hdma_adc1.Init.PeriphDataAlignment = DMA_PDATAALIGN_WORD;   
    hdma_adc1.Init.MemDataAlignment = DMA_MDATAALIGN_WORD;      
    hdma_adc1.Init.Mode = DMA_CIRCULAR;                          /* 循环模式 */
    hdma_adc1.Init.Priority = DMA_PRIORITY_HIGH;                 /* 高优先级 */
    if (HAL_DMA_Init(&hdma_adc1) != HAL_OK)
    {
      Error_Handler();
    }

    /* 关联DMA到ADC */
    __HAL_LINKDMA(adcHandle, DMA_Handle, hdma_adc1);

    /* 使能DMA中断 */
    HAL_NVIC_SetPriority(DMA1_Channel1_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(DMA1_Channel1_IRQn);
  }

  /* ADC2 MSP初始化 - PA4(ADC2_IN17) */
  else if (adcHandle->Instance == ADC2)
  {
    PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC12;
    PeriphClkInit.Adc12ClockSelection = RCC_ADC12CLKSOURCE_SYSCLK;
    if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
    {
      Error_Handler();
    }
	
	__HAL_RCC_ADC12_CLK_ENABLE();
	
    __HAL_RCC_GPIOA_CLK_ENABLE();
	
    GPIO_InitStruct.Pin = GPIO_PIN_4;                       
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
	
	/* DMA配置 - 32位传输，循环模式 */
    hdma_adc2.Instance = DMA1_Channel2;
    hdma_adc2.Init.Request = DMA_REQUEST_ADC2;
    hdma_adc2.Init.Direction = DMA_PERIPH_TO_MEMORY;
    hdma_adc2.Init.PeriphInc = DMA_PINC_DISABLE;
    hdma_adc2.Init.MemInc = DMA_MINC_ENABLE;
    hdma_adc2.Init.PeriphDataAlignment = DMA_PDATAALIGN_WORD;   
    hdma_adc2.Init.MemDataAlignment = DMA_MDATAALIGN_WORD;      
    hdma_adc2.Init.Mode = DMA_CIRCULAR;                          /* 循环模式 */
    hdma_adc2.Init.Priority = DMA_PRIORITY_HIGH;                 /* 高优先级 */
    if (HAL_DMA_Init(&hdma_adc2) != HAL_OK)
    {
      Error_Handler();
    }
    /* 关联DMA到ADC */
    __HAL_LINKDMA(adcHandle, DMA_Handle, hdma_adc2);

    /* 使能DMA中断 */
    HAL_NVIC_SetPriority(DMA1_Channel2_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(DMA1_Channel2_IRQn);

  }

	/* ADC3 MSP初始化 - PE9(ADC3_IN2) */
	else if (adcHandle->Instance == ADC3)
	{
		PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC345;
		PeriphClkInit.Adc345ClockSelection = RCC_ADC345CLKSOURCE_SYSCLK;
		HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit);

		HAL_RCC_ADC345_CLK_ENABLED++;
		if (HAL_RCC_ADC345_CLK_ENABLED == 1)
		{
		  __HAL_RCC_ADC345_CLK_ENABLE();
		}

		__HAL_RCC_GPIOE_CLK_ENABLE();
		GPIO_InitStruct.Pin = GPIO_PIN_9;                        /* PE9 */
		GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

		/* ? 添加：ADC3 DMA配置 */
		hdma_adc3.Instance = DMA1_Channel3;
		hdma_adc3.Init.Request = DMA_REQUEST_ADC3;
		hdma_adc3.Init.Direction = DMA_PERIPH_TO_MEMORY;
		hdma_adc3.Init.PeriphInc = DMA_PINC_DISABLE;
		hdma_adc3.Init.MemInc = DMA_MINC_ENABLE;
		hdma_adc3.Init.PeriphDataAlignment = DMA_PDATAALIGN_WORD;
		hdma_adc3.Init.MemDataAlignment = DMA_MDATAALIGN_WORD;
		hdma_adc3.Init.Mode = DMA_CIRCULAR;
		hdma_adc3.Init.Priority = DMA_PRIORITY_HIGH;
		if (HAL_DMA_Init(&hdma_adc3) != HAL_OK)
		{
		  Error_Handler();
		}
		
		/* ? 添加：链接DMA到ADC */
		__HAL_LINKDMA(adcHandle, DMA_Handle, hdma_adc3);
		
		/* ? 添加：DMA中断配置 */
		HAL_NVIC_SetPriority(DMA1_Channel3_IRQn, 0, 0);
		HAL_NVIC_EnableIRQ(DMA1_Channel3_IRQn);
	}
  /* ADC4 MSP初始化 - PE14(ADC4_IN1) */
  else if (adcHandle->Instance == ADC4)
  {
    PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC345;
    PeriphClkInit.Adc345ClockSelection = RCC_ADC345CLKSOURCE_SYSCLK;
    HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit);

    HAL_RCC_ADC345_CLK_ENABLED++;
    if (HAL_RCC_ADC345_CLK_ENABLED == 1)
    {
      __HAL_RCC_ADC345_CLK_ENABLE();
    }

    __HAL_RCC_GPIOE_CLK_ENABLE();
    GPIO_InitStruct.Pin = GPIO_PIN_14;                       /* PE14 - ADC4_IN1 */
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);
  }

  /* ADC5 MSP初始化 - PE8(ADC5_IN6) */
  else if (adcHandle->Instance == ADC5)
  {
    PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC345;
    PeriphClkInit.Adc345ClockSelection = RCC_ADC345CLKSOURCE_SYSCLK;
    HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit);

    HAL_RCC_ADC345_CLK_ENABLED++;
    if (HAL_RCC_ADC345_CLK_ENABLED == 1)
    {
      __HAL_RCC_ADC345_CLK_ENABLE();
    }

    __HAL_RCC_GPIOE_CLK_ENABLE();
    GPIO_InitStruct.Pin = GPIO_PIN_8;                         /* PE8 - ADC5_IN6 */
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);
  }
}

/**
  * @brief  ADC MSP反初始化
  */
void HAL_ADC_MspDeInit(ADC_HandleTypeDef* adcHandle)
{
  /* ADC1反初始化 */
  if (adcHandle->Instance == ADC1)
  {
    __HAL_RCC_ADC12_CLK_DISABLE();
	HAL_DMA_DeInit(adcHandle->DMA_Handle);
    HAL_GPIO_DeInit(GPIOA, GPIO_PIN_2);
  }

  /* ADC2反初始化 */
  else if (adcHandle->Instance == ADC2)
  {
    __HAL_RCC_ADC12_CLK_DISABLE();
	HAL_DMA_DeInit(adcHandle->DMA_Handle);
    HAL_GPIO_DeInit(GPIOA, GPIO_PIN_4);
  }

  /* ADC3反初始化 */
  else if (adcHandle->Instance == ADC3)
  {
    HAL_RCC_ADC345_CLK_ENABLED--;
    if (HAL_RCC_ADC345_CLK_ENABLED == 0)
    {
      __HAL_RCC_ADC345_CLK_DISABLE();
    }
	HAL_DMA_DeInit(adcHandle->DMA_Handle);
    HAL_GPIO_DeInit(GPIOE, GPIO_PIN_9);
  }

  /* ADC4反初始化 */
  else if (adcHandle->Instance == ADC4)
  {
    HAL_RCC_ADC345_CLK_ENABLED--;
    if (HAL_RCC_ADC345_CLK_ENABLED == 0)
    {
      __HAL_RCC_ADC345_CLK_DISABLE();
    }
    HAL_GPIO_DeInit(GPIOE, GPIO_PIN_14);
  }

  /* ADC5反初始化 */
  else if (adcHandle->Instance == ADC5)
  {
    HAL_RCC_ADC345_CLK_ENABLED--;
    if (HAL_RCC_ADC345_CLK_ENABLED == 0)
    {
      __HAL_RCC_ADC345_CLK_DISABLE();
    }
    HAL_GPIO_DeInit(GPIOE, GPIO_PIN_8);
  }
}

/*============================================================================
 * 单通道偏置自动校准（可复用原语）
 *
 * 用法：传入任意一路ADC的DMA落点地址 + 偏置输出地址，其余全自动：
 *  - 采样窗自动补齐为整数个工频周期 → 无论通道安静还是叠着50Hz，
 *    均值都严格等于直流偏置
 *  - 按实测波动自动分类：安静通道按纯直流严查span；
 *    带交流的通道改查贴轨削顶（正弦摆幅本身是正常的）
 *  - 内置重试；最终失败时 *offset_out 回退默认值
 *
 * 前提：该ADC已在TIM6触发下经DMA持续更新；功率级封波。
 *============================================================================*/
HAL_StatusTypeDef ADC_CalibrateChannelOffset(volatile const uint32_t *sample,
                                             uint16_t *offset_out)
{
  uint32_t attempt;

  if ((sample == NULL) || (offset_out == NULL))
  {
    return HAL_ERROR;
  }
  *offset_out = ADC_OFFSET_DEFAULT_COUNTS;

  for (attempt = 0U; attempt < ADC_CAL_RETRY_COUNT; attempt++)
  {
    uint32_t sum = 0U;
    uint32_t vmin = ADC_12BIT_MASK;
    uint32_t vmax = 0U;
    uint32_t n = ADC_OFFSET_SAMPLE_COUNT;
    uint32_t per_cycle, rem, i, avg, span, next_tick;

    /* 采样窗补齐到整数个工频周期：256点@1ms → 260点 = 13个周期 */
    per_cycle = ADC_CAL_LINE_PERIOD_MS / ADC_OFFSET_SAMPLE_INTERVAL_MS;
    rem = n % per_cycle;
    if (rem != 0U) { n += (per_cycle - rem); }

    HAL_Delay(ADC_OFFSET_SETTLE_TIME_MS);

    /* 按systick绝对节拍采样，避免HAL_Delay累积误差破坏整周期对齐 */
    next_tick = HAL_GetTick();
    for (i = 0U; i < n; i++)
    {
      uint32_t raw;
      next_tick += ADC_OFFSET_SAMPLE_INTERVAL_MS;
      while ((int32_t)(HAL_GetTick() - next_tick) < 0) { /* 等待节拍 */ }

      raw = (*sample) & ADC_12BIT_MASK;
      sum += raw;
      if (raw < vmin) { vmin = raw; }
      if (raw > vmax) { vmax = raw; }
    }

    avg  = (sum + (n / 2U)) / n;
    span = vmax - vmin;

    /* 判定1：偏置均值必须落在合法窗内 */
    if ((avg < ADC_OFFSET_VALID_MIN_COUNTS) ||
        (avg > ADC_OFFSET_VALID_MAX_COUNTS))
    {
      continue;
    }

    /* 判定2：按实测波动自动分类 */
    if (span > ADC_OFFSET_MAX_SPAN_COUNTS)
    {
      /* 通道叠着交流：整周期均值仍是准确偏置，但贴轨削顶说明
       * 量程或接线异常，此时均值不可信 → 重试 */
      if ((vmin <= ADC_CAL_CLIP_GUARD) ||
          (vmax >= (ADC_12BIT_MASK - ADC_CAL_CLIP_GUARD)))
      {
        continue;
      }
    }

    *offset_out = (uint16_t)avg;
    return HAL_OK;
  }

  return HAL_ERROR;
}

/*============================================================================
 * 板级开机校准：逐通道调用原语，失败位记入 adc_offset_fail_mask
 * bit0 = uo输出电压(ADC1)  bit1 = 支路电流(ADC3)  bit2 = ui输入电压(ADC2/PA4)
 *============================================================================*/
extern uint32_t ADC1_Data[];
extern uint32_t ADC2_Data[];
extern uint32_t ADC3_Data[];

HAL_StatusTypeDef Board_CalibrateAdcOffsets(void)
{
  adc_offset_fail_mask = 0U;

  if (ADC_CalibrateChannelOffset(&ADC1_Data[0], &adc1_offset) != HAL_OK)
  {
    adc_offset_fail_mask |= (1UL << 0);
  }
  if (ADC_CalibrateChannelOffset(&ADC3_Data[0], &adc3_offset) != HAL_OK)
  {
    adc_offset_fail_mask |= (1UL << 1);
  }
#if UI_SENSE_READY
  if (ADC_CalibrateChannelOffset(&ADC2_Data[0], &adc2_offset) != HAL_OK)
  {
    adc_offset_fail_mask |= (1UL << 2);
  }
#endif
  adc_offset_calibration_ok = (adc_offset_fail_mask == 0U) ? 1U : 0U;
  return (adc_offset_calibration_ok != 0U) ? HAL_OK : HAL_ERROR;
}

