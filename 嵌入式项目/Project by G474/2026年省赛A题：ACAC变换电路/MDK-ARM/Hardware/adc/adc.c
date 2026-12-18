#include "adc.h"
#include "main.h"

ADC_HandleTypeDef hadc1;
static uint8_t adc_initialized = 0;
static char last_error[50] = "Not initialized";

void MX_ADC1_Init(void)
{
  ADC_MultiModeTypeDef multimode = {0};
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
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.DMAContinuousRequests = DISABLE;
  hadc1.Init.Overrun = ADC_OVR_DATA_PRESERVED;
  hadc1.Init.OversamplingMode = DISABLE;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }
  multimode.Mode = ADC_MODE_INDEPENDENT;
  if (HAL_ADCEx_MultiModeConfigChannel(&hadc1, &multimode) != HAL_OK)
  {
    Error_Handler();
  }
  sConfig.Channel = ADC_CHANNEL_1;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_47CYCLES_5;
  sConfig.SingleDiff = ADC_SINGLE_ENDED;
  sConfig.OffsetNumber = ADC_OFFSET_NONE;
  sConfig.Offset = 0;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
}

void HAL_ADC_MspInit(ADC_HandleTypeDef* adcHandle)
{

  GPIO_InitTypeDef GPIO_InitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};
  if(adcHandle->Instance==ADC1)
  {
	PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC12;
    PeriphClkInit.Adc12ClockSelection = RCC_ADC12CLKSOURCE_SYSCLK;
    if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
    {
      Error_Handler();
    }


    __HAL_RCC_ADC12_CLK_ENABLE();

    __HAL_RCC_GPIOA_CLK_ENABLE();
    GPIO_InitStruct.Pin = GPIO_PIN_0;
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
  }
}

void HAL_ADC_MspDeInit(ADC_HandleTypeDef* adcHandle)
{

  if(adcHandle->Instance==ADC1)
  {
    __HAL_RCC_ADC12_CLK_DISABLE();

    HAL_GPIO_DeInit(GPIOA, GPIO_PIN_0);
  }
}

void ADC_Calibration(void)// 添加ADC校准（G4系列需要）
{
  HAL_Delay(100);  // 等待ADC稳定
  if (HAL_ADCEx_Calibration_Start(&hadc1, ADC_SINGLE_ENDED) != HAL_OK)
  {
    // 校准失败处理
    LCD_DisplayString(25, 256, "Calib Fail");
  }
  else
  {
    LCD_DisplayString(25, 256, "Calib running...  ");
  }
  HAL_Delay(100);
}

uint8_t ADC_Init(void)
{
    if (adc_initialized) 
	{
        return 1;  // 已经初始化过了
    }
    
    // 硬件初始化
    MX_ADC1_Init();
    
    // 等待稳定
    HAL_Delay(100);
    
    // 执行校准
    if (HAL_ADCEx_Calibration_Start(&hadc1, ADC_SINGLE_ENDED) != HAL_OK) {
        sprintf(last_error, "Calibration failed");
        return 0;
    }
    
    HAL_Delay(50);
    adc_initialized = 1;
    sprintf(last_error, "OK");
    return 1;
}

uint32_t ADC_ReadRaw(void)
{
    if (!adc_initialized) 
	{
        sprintf(last_error, "ADC not initialized");
        return 0;
    }
    
    uint32_t result = 0;
    
    // 启动转换
    if (HAL_ADC_Start(&hadc1) != HAL_OK) 
	{
        sprintf(last_error, "Start failed");
        return 0;
    }
    
    // 等待转换完成
    if (HAL_ADC_PollForConversion(&hadc1, 100) != HAL_OK) 
	{
        HAL_ADC_Stop(&hadc1);
        sprintf(last_error, "Conversion timeout");
        return 0;
    }
    
    // 读取结果
    result = HAL_ADC_GetValue(&hadc1);
    HAL_ADC_Stop(&hadc1);
    
    sprintf(last_error, "OK");
    return result;
}

