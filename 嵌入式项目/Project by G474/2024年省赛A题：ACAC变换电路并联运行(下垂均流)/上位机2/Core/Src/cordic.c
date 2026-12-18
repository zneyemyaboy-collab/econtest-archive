/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    cordic.c
  * @brief   CORDIC配置 - 三角函数硬件加速
  ******************************************************************************
  * @attention
  * Copyright (c) 2024 STMicroelectronics
  ******************************************************************************
  */
/* USER CODE END Header */

#include "cordic.h"

CORDIC_HandleTypeDef hcordic;

/*============================================================================
 * CORDIC初始化 - 使用同步轮询模式
 *============================================================================*/
void MX_CORDIC_Init(void)
{
    /* 1. 基础初始化 */
    hcordic.Instance = CORDIC;
    if (HAL_CORDIC_Init(&hcordic) != HAL_OK)
    {
        Error_Handler();
    }

    /* 2. 配置CORDIC为正余弦模式 */
    CORDIC_ConfigTypeDef cordicConfig;
    cordicConfig.Function  = CORDIC_FUNCTION_COSINE;    // Cosine模式（同时支持sin）
    cordicConfig.Precision = CORDIC_PRECISION_6CYCLES;  // 6周期精度
    cordicConfig.Scale     = CORDIC_SCALE_0;           // 无缩放
    cordicConfig.NbWrite   = CORDIC_NBWRITE_1;                         // 1个输入（角度）
    cordicConfig.NbRead    = CORDIC_NBREAD_2;                         // 2个输出（cos, sin）
    cordicConfig.InSize    = CORDIC_INSIZE_32BITS;      // 32位输入
    cordicConfig.OutSize   = CORDIC_OUTSIZE_32BITS;     // 32位输出

    if (HAL_CORDIC_Configure(&hcordic, &cordicConfig) != HAL_OK)
    {
        Error_Handler();
    }
}

/*============================================================================
 * CORDIC MSP初始化
 *============================================================================*/
void HAL_CORDIC_MspInit(CORDIC_HandleTypeDef* cordicHandle)
{
    if(cordicHandle->Instance == CORDIC)
    {
        /* 使能CORDIC时钟 */
        __HAL_RCC_CORDIC_CLK_ENABLE();
    }
}

void HAL_CORDIC_MspDeInit(CORDIC_HandleTypeDef* cordicHandle)
{
    if(cordicHandle->Instance == CORDIC)
    {
        /* 禁止CORDIC时钟 */
        __HAL_RCC_CORDIC_CLK_DISABLE();
    }
}

/*============================================================================
 * 角度归一化 - 将角度映射到 [-π, π)
 * 这是修复cos跳变的关键！
 *============================================================================*/
static inline float normalize_angle(float angle)
{    
    // 快速归一化到 [-2π, 2π)
    if (angle >= value_2pi)
    {
        angle = fmodf(angle, value_2pi);
    }
    else if (angle < 0)
    {
        angle = fmodf(angle, value_2pi);
        if (angle < 0)
            angle += value_2pi;
    }
    
    // 调整到 [-π, π)
    if (angle >= PI)
        angle -= value_2pi;
    
    return angle;
}

/*============================================================================
 * 将弧度转换为Q1.31定点格式
 * 输入范围: [-π, π] → Q1.31: [-2147483648, 2147483647]
 *============================================================================*/
static inline int32_t float_to_q31(float angle_rad)
{
    // 归一化到 [-1, 1] (对应 [-π, π])
    float norm = angle_rad / (float)PI;
    // 转换为Q1.31
    return (int32_t)(norm * 2147483648.0f);
}

/*============================================================================
 * 将Q1.31转换为浮点数
 * Q1.31: [-2147483648, 2147483647] → [-1.0, 1.0]
 *============================================================================*/
static inline float q31_to_float(int32_t q31)
{
    return (float)q31 / 2147483648.0f;
}

/*============================================================================
 * 同时计算sin和cos - 主要使用的函数
 * 输入: angle_rad - 弧度值，范围 [-π, π]
 * 输出: *p_sin - sin结果, *p_cos - cos结果
 *============================================================================*/
/*============================================================================
 * 同时计算sin和cos（已修复角度归一化问题）
 *============================================================================*/
void cordic_sin_cos(float angle_rad, float *p_sin, float *p_cos)
{
    // ? 关键修复：先归一化角度！
    float normalized = normalize_angle(angle_rad);
    
    int32_t input = float_to_q31(normalized);
    int32_t results[2];

    if (HAL_CORDIC_Calculate(&hcordic, &input, results, 1, 100) != HAL_OK)
    {
        *p_sin = sinf(angle_rad);  // FPU后备
        *p_cos = cosf(angle_rad);
        return;
    }

    *p_cos = q31_to_float(results[0]);
    *p_sin = q31_to_float(results[1]);
}

/*============================================================================
 * 仅计算sin
 *============================================================================*/
float cordic_sin(float angle_rad)
{
    float s, c;
    cordic_sin_cos(angle_rad, &s, &c);
    return s;
}

/*============================================================================
 * 仅计算cos
 *============================================================================*/
float cordic_cos(float angle_rad)
{
    float s, c;
    cordic_sin_cos(angle_rad, &s, &c);
    return c;
}