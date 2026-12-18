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
    static uint8_t key_up = 1;

    if (mode)
    {
        key_up = 1;
    }

    if (key_up && (KEY1 == GPIO_PIN_RESET || KEY2 == GPIO_PIN_RESET || KEY3 == GPIO_PIN_RESET ||
                   KEY4 == GPIO_PIN_RESET || KEY5 == GPIO_PIN_RESET))
    {
        HAL_Delay(100);
        key_up = 0;
        if (KEY1 == GPIO_PIN_RESET)
            return KEY1_PRES;
        else if (KEY2 == GPIO_PIN_RESET)
            return KEY2_PRES;
        else if (KEY3 == GPIO_PIN_RESET)
            return KEY3_PRES;
        else if (KEY4 == GPIO_PIN_RESET)
            return KEY4_PRES;
        else if (KEY5 == GPIO_PIN_RESET)
            return KEY5_PRES;
    }
    else if (KEY1 == GPIO_PIN_SET && KEY2 == GPIO_PIN_SET && KEY3 == GPIO_PIN_SET &&
             KEY4 == GPIO_PIN_SET && KEY5 == GPIO_PIN_SET)
    {
        key_up = 1;
    }

    return 0;
}
