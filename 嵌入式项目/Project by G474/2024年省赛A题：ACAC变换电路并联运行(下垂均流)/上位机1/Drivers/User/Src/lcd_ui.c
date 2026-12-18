#include "lcd_ui.h"

extern uint32_t ADC1_Data[ADC_BUFFER_SIZE];
extern uint32_t ADC2_Data[ADC_BUFFER_SIZE];

void LCD_UI_WaveForm(void)
{         
	static uint32_t last_draw = 0;
    uint32_t now = HAL_GetTick();

    if (now - last_draw < 30) return;    // 30ms刷新一次
    last_draw = now;
	
    // 重画中心线
    LCD_DrawLine(WAVE_START_X, CENTER_Y, WAVE_END_X, CENTER_Y, GRID_COLOR);
    
    // ========== 画电压波形 (蓝色) ==========
    int prev_y_v = 0;
    for (int i = 0; i < ADC_BUFFER_SIZE; i++)
    {
        // X坐标
        int x = WAVE_START_X + i * WAVE_WIDTH / ADC_BUFFER_SIZE;
        
        // Y坐标计算
        int adc_val = ADC1_Data[i];
        // 限幅
        if (adc_val > 4095) adc_val = 4095;
        if (adc_val < 0) adc_val = 0;
        
        // ADC值 -> 屏幕Y坐标 (以中心为基准)
        int y = CENTER_Y - (int)((adc_val - 2048) * (WAVE_HEIGHT / 2) / 2048 * VOLTAGE_GAIN);
        
        // 限幅到显示区域
        if (y < WAVE_START_Y) y = WAVE_START_Y;
        if (y > WAVE_END_Y - 1) y = WAVE_END_Y - 1;
        
        // 画线段（除了第一个点）
        if (i > 0)
        {
            LCD_DrawLine(x - WAVE_WIDTH / ADC_BUFFER_SIZE, prev_y_v, x, y, VOLTAGE_COLOR);
        }
        prev_y_v = y;
    }
    
    // ========== 画电流波形 (红色) ==========
    int prev_y_i = 0;
    for (int i = 0; i < ADC_BUFFER_SIZE; i++)
    {
        int x = WAVE_START_X + i * WAVE_WIDTH / ADC_BUFFER_SIZE;
        
        int adc_val = ADC2_Data[i];
        if (adc_val > 4095) adc_val = 4095;
        if (adc_val < 0) adc_val = 0;
        
        int y = CENTER_Y - (int)((adc_val - 2048) * (WAVE_HEIGHT / 2) / 2048 * CURRENT_GAIN);
        
        if (y < WAVE_START_Y) y = WAVE_START_Y;
        if (y > WAVE_END_Y - 1) y = WAVE_END_Y - 1;
        
        if (i > 0)
        {
            LCD_DrawLine(x - WAVE_WIDTH / ADC_BUFFER_SIZE, prev_y_i, x, y, CURRENT_COLOR);
        }
        prev_y_i = y;
    }
	// ========== 清屏：填充背景色 ==========
    LCD_Fill(WAVE_START_X, WAVE_START_Y, WAVE_END_X, WAVE_END_Y, WHITE);


}


