#include "key.h"

void KEY_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOE_CLK_ENABLE();
    __HAL_RCC_GPIOF_CLK_ENABLE();

    GPIO_InitStruct.Pin = KEY1_GPIO_PIN | KEY2_GPIO_PIN | KEY4_GPIO_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = KEY3_GPIO_PIN | KEY5_GPIO_PIN;
    HAL_GPIO_Init(GPIOF, &GPIO_InitStruct);
}

uint8_t KEY_Scan(uint8_t mode)
{
    static uint8_t candidate_key = 0U;
    static uint8_t stable_key = 0U;
    static uint32_t candidate_since_ms = 0U;
    uint8_t raw_key = 0U;
    uint32_t now_ms = HAL_GetTick();

    if (KEY1 == GPIO_PIN_RESET)
    {
        raw_key = KEY1_PRES;
    }
    else if (KEY2 == GPIO_PIN_RESET)
    {
        raw_key = KEY2_PRES;
    }
    else if (KEY3 == GPIO_PIN_RESET)
    {
        raw_key = KEY3_PRES;
    }
    else if (KEY4 == GPIO_PIN_RESET)
    {
        raw_key = KEY4_PRES;
    }
    else if (KEY5 == GPIO_PIN_RESET)
    {
        raw_key = KEY5_PRES;
    }

    /* mode非零时重新开始检测，但不阻塞主循环。 */
    if (mode != 0U)
    {
        candidate_key = raw_key;
        stable_key = 0U;
        candidate_since_ms = now_ms;
        return 0U;
    }

    if (raw_key != candidate_key)
    {
        candidate_key = raw_key;
        candidate_since_ms = now_ms;
        return 0U;
    }

    /* 电平连续稳定20ms后才确认；只在“松开→按下”时发布一次事件。 */
    if ((raw_key != stable_key) &&
        ((uint32_t)(now_ms - candidate_since_ms) >= 20U))
    {
        stable_key = raw_key;
        if (stable_key != 0U)
        {
            return stable_key;
        }
    }

    return 0U;
}
