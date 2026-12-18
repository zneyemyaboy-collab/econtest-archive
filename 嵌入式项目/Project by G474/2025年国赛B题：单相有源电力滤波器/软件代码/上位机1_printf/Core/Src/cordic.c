/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    cordic.c
  * @brief   This file provides code for the configuration
  *          of the CORDIC instances.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2024 STMicroelectronics.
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
#include "cordic.h"

CORDIC_HandleTypeDef hcordic;

void MX_CORDIC_Init(void)
{
    hcordic.Instance = CORDIC;
    if (HAL_CORDIC_Init(&hcordic) != HAL_OK)
    {
        Error_Handler();
    }

    // 配置 CORDIC 工作模式
    CORDIC_ConfigTypeDef cordicConfig;
    cordicConfig.Function  = CORDIC_FUNCTION_COSINE;   // 同时计算余弦和正弦
    cordicConfig.Precision = CORDIC_PRECISION_6CYCLES; // 精度/速度折中（可选6~8）
    cordicConfig.Scale     = CORDIC_SCALE_0;           // 无缩放
    cordicConfig.NbWrite   = 1;                        // 每次写入 1 个数据（角度）
    cordicConfig.NbRead    = 2;                        // 每次读出 2 个数据（余弦、正弦）
    cordicConfig.InSize    = CORDIC_INSIZE_32BITS;     // 输入数据位宽（通常默认32位）
    cordicConfig.OutSize   = CORDIC_OUTSIZE_32BITS;    // 输出数据位宽

    if (HAL_CORDIC_Configure(&hcordic, &cordicConfig) != HAL_OK)
    {
        Error_Handler();
    }
}

void HAL_CORDIC_MspInit(CORDIC_HandleTypeDef* cordicHandle)
{

  if(cordicHandle->Instance==CORDIC)
  {
    /* CORDIC clock enable */
    __HAL_RCC_CORDIC_CLK_ENABLE();
  }
}

void HAL_CORDIC_MspDeInit(CORDIC_HandleTypeDef* cordicHandle)
{

  if(cordicHandle->Instance==CORDIC)
  {
    /* Peripheral clock disable */
    __HAL_RCC_CORDIC_CLK_DISABLE();
  }
}

// 将浮点角度（弧度）转换为CORDIC需要的Q1.31格式
// 输入范围：[-π, π] 映射到 [-2^31, 2^31 - 1]
int32_t float_to_q31(float angle_rad)
{
    // 归一化到 [-1.0, 1.0] 范围，对应 [-π, π]
    float norm = angle_rad / (float)M_PI;
    // 转换为Q1.31：乘以2^31，并取整
    return (int32_t)(norm * 2147483648.0f);  // 2^31 = 2147483648
}

// 将CORDIC输出的Q1.31格式转换为浮点数（正余弦值）
// 输出范围：[-1.0, 1.0]
float q31_to_float(int32_t q31)
{
    return (float)q31 / 2147483648.0f;
}

// 使用 CORDIC 同时计算 sin 和 cos（一次硬件调用）
void cordic_sin_cos(float angle_rad, float *p_sin, float *p_cos)
{
    int32_t input = float_to_q31(angle_rad);
    int32_t results[2];   // 第一个输出为 COS，第二个为 SIN（取决于配置）

    // 执行 CORDIC 计算（轮询模式）
    // 注意：NbCalc = 1 表示执行一次计算，输出两个数据（由配置决定）
    if (HAL_CORDIC_Calculate(&hcordic, &input, results, 1, 1000) != HAL_OK)
    {
        // 错误处理（可根据需要添加）
        *p_sin = 0.0f;
        *p_cos = 1.0f;
        return;
    }

    // 转换结果：假设 CORDIC 配置为输出 COS 在前，SIN 在后
    *p_cos = q31_to_float(results[0]);
    *p_sin = q31_to_float(results[1]);
}

// 仅计算 sin（内部调用上述函数，适用于只需 sin 的场景）
float cordic_sin(float angle_rad)
{
    float s, c;
    cordic_sin_cos(angle_rad, &s, &c);
    return s;
}

// 仅计算 cos（内部调用上述函数，适用于只需 cos 的场景）
float cordic_cos(float angle_rad)
{
    float s, c;
    cordic_sin_cos(angle_rad, &s, &c);
    return c;
}