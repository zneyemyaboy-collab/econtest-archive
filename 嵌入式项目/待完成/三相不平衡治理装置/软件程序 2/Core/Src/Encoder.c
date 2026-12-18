#include "Encoder.h"
#include "main.h"

TIM_HandleTypeDef htim5;
int32_t last_count = 0;

#define LIMIT_MIN -100
#define LIMIT_MAX 100

#define LIMIT_MIN_2 -628
#define LIMIT_MAX_2 628

static int32_t last_raw_position = 0;
static int32_t limited_position = 0;

// 使用TIM5编码器模式 - 引脚PA0/PA1
void Encoder_TIM5_Init(void)
{
    TIM_Encoder_InitTypeDef sConfig = {0};

    __HAL_RCC_TIM5_CLK_ENABLE();
    
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    __HAL_RCC_GPIOA_CLK_ENABLE();
    
    // PA0(TIM5_CH1), PA1(TIM5_CH2)
    GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF2_TIM5;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    htim5.Instance = TIM5;
    htim5.Init.Prescaler = 0;
    htim5.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim5.Init.Period = 0xFFFFFFFF;  // 32位最大值
    htim5.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim5.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;

    sConfig.EncoderMode = TIM_ENCODERMODE_TI12;
    sConfig.IC1Polarity = TIM_ICPOLARITY_RISING;
    sConfig.IC1Selection = TIM_ICSELECTION_DIRECTTI;
    sConfig.IC1Prescaler = TIM_ICPSC_DIV1;
    sConfig.IC1Filter = 0x0F;  // 较强滤波
    sConfig.IC2Polarity = TIM_ICPOLARITY_RISING;
    sConfig.IC2Selection = TIM_ICSELECTION_DIRECTTI;
    sConfig.IC2Prescaler = TIM_ICPSC_DIV1;
    sConfig.IC2Filter = 0x0F;

    if (HAL_TIM_Encoder_Init(&htim5, &sConfig) != HAL_OK)
    {
        Error_Handler();
    }

    HAL_TIM_Encoder_Start(&htim5, TIM_CHANNEL_ALL);
}

int32_t Encoder_GetSpeed(void)
{
    int32_t current_count = __HAL_TIM_GET_COUNTER(&htim5);
    int32_t diff = current_count - last_count;
    last_count = current_count;
    return diff;
}

int32_t Encoder_GetPosition(void)
{
    // 获取当前原始计数值
    uint32_t current_raw = __HAL_TIM_GET_COUNTER(&htim5);
    
    // 计算差值（处理32位溢出）
    int32_t raw_diff = (int32_t)current_raw - (int32_t)last_raw_position;
    last_raw_position = current_raw;
    
    // 累加到限制位置
    limited_position += raw_diff;
    
    // 限制范围
    if (limited_position > LIMIT_MAX)
        limited_position = LIMIT_MAX;
    else if (limited_position < LIMIT_MIN)
        limited_position = LIMIT_MIN;
    
    return limited_position;
}

int32_t Encoder_GetPosition_2(void)
{
    // 获取当前原始计数值
    uint32_t current_raw = __HAL_TIM_GET_COUNTER(&htim5);
    
    // 计算差值（处理32位溢出）
    int32_t raw_diff = (int32_t)current_raw - (int32_t)last_raw_position;
    last_raw_position = current_raw;
    
    // 累加到限制位置
    limited_position += raw_diff;
    
    // 限制范围
    if (limited_position > LIMIT_MAX_2)
        limited_position = LIMIT_MAX_2;
    else if (limited_position < LIMIT_MIN_2)
        limited_position = LIMIT_MIN_2;
    
    return limited_position;
}

