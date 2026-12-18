#include "MatrixKey.h"
#include "main.h"

static uint8_t ReadColumns(void)
{
    uint8_t cols = 0;
    cols |= (uint8_t)(HAL_GPIO_ReadPin(KEY_COL_PORT, KEY_COL1_PIN) << 3);
    cols |= (uint8_t)(HAL_GPIO_ReadPin(KEY_COL_PORT, KEY_COL2_PIN) << 2);
    cols |= (uint8_t)(HAL_GPIO_ReadPin(KEY_COL_PORT, KEY_COL3_PIN) << 1);
    cols |= (uint8_t)(HAL_GPIO_ReadPin(KEY_COL_PORT, KEY_COL4_PIN));
    return cols;
}

static uint8_t MatrixKey_ScanRow(void)
{
    uint8_t cols = ReadColumns();
    if (cols != 0x0F)
    {
        HAL_Delay(5);
        cols = ReadColumns();
        if (cols != 0x0F)
        {
            if ((cols & 0x08) == 0) return 1;
            if ((cols & 0x04) == 0) return 2;
            if ((cols & 0x02) == 0) return 3;
            if ((cols & 0x01) == 0) return 4;
            return 0;
        }
    }
    return 0;
}

void MatrixKey_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOD_CLK_ENABLE();

    GPIO_InitStruct.Pin = KEY_ROW1_PIN | KEY_ROW2_PIN | KEY_ROW3_PIN | KEY_ROW4_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(KEY_ROW_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = KEY_COL1_PIN | KEY_COL2_PIN | KEY_COL3_PIN | KEY_COL4_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(KEY_COL_PORT, &GPIO_InitStruct);

    HAL_GPIO_WritePin(KEY_ROW_PORT, KEY_ROW1_PIN | KEY_ROW2_PIN | KEY_ROW3_PIN | KEY_ROW4_PIN, GPIO_PIN_SET);
}

uint8_t MatrixKey_Scan(void)
{
    uint8_t key_num = 0;
    uint8_t col_num = 0;

    HAL_GPIO_WritePin(KEY_ROW_PORT, KEY_ROW1_PIN, GPIO_PIN_RESET);
    col_num = MatrixKey_ScanRow();
    if (col_num != 0)
    {
        while (MatrixKey_ScanRow() != 0);
        key_num = col_num;
    }
    HAL_GPIO_WritePin(KEY_ROW_PORT, KEY_ROW1_PIN, GPIO_PIN_SET);
    if (key_num != 0) return key_num;

    HAL_GPIO_WritePin(KEY_ROW_PORT, KEY_ROW2_PIN, GPIO_PIN_RESET);
    col_num = MatrixKey_ScanRow();
    if (col_num != 0)
    {
        while (MatrixKey_ScanRow() != 0);
        key_num = 4 + col_num;
    }
    HAL_GPIO_WritePin(KEY_ROW_PORT, KEY_ROW2_PIN, GPIO_PIN_SET);
    if (key_num != 0) return key_num;

    HAL_GPIO_WritePin(KEY_ROW_PORT, KEY_ROW3_PIN, GPIO_PIN_RESET);
    col_num = MatrixKey_ScanRow();
    if (col_num != 0)
    {
        while (MatrixKey_ScanRow() != 0);
        key_num = 8 + col_num;
    }
    HAL_GPIO_WritePin(KEY_ROW_PORT, KEY_ROW3_PIN, GPIO_PIN_SET);
    if (key_num != 0) return key_num;

    HAL_GPIO_WritePin(KEY_ROW_PORT, KEY_ROW4_PIN, GPIO_PIN_RESET);
    col_num = MatrixKey_ScanRow();
    if (col_num != 0)
    {
        while (MatrixKey_ScanRow() != 0);
        key_num = 12 + col_num;
    }
    HAL_GPIO_WritePin(KEY_ROW_PORT, KEY_ROW4_PIN, GPIO_PIN_SET);

    return key_num;
}
