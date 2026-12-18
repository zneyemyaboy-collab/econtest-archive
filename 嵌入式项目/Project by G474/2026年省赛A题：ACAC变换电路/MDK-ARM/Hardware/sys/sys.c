#include "main.h"

void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /* 配置调压器为Scale 1模式，以支持最高频率 */
  HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1);

  /* 振荡器配置 */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;                  // 启用外部高速时钟
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;              // 启用PLL
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;      // PLLԴΪHSE
  RCC_OscInitStruct.PLL.PLLM = RCC_PLLM_DIV2;               // HSE分频: 8MHz / 2 = 4MHz
  RCC_OscInitStruct.PLL.PLLN = 85;                          // PLL倍频: 4MHz * 85 = 340MHz
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;               // PLLP分频: 340MHz / 2 = 170MHz
  RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;               // 其他PLL输出分频（根据需要调整）
  RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /* 时钟树配置 */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;  // 系统时钟源为PLL
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;         // AHB时钟 = 170MHz
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;          // APB1时钟 = 170MHz
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;          // APB2时钟 = 170MHz

  /* 配置FLASH延迟为5个周期，以匹配170MHz主频 */
  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
}

