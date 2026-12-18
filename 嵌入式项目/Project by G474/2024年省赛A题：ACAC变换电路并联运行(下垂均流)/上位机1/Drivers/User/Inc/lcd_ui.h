#ifndef __LCD_UI_H__
#define __LCD_UI_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

#define WAVE_MARGIN    0
#define WAVE_START_X   WAVE_MARGIN
#define WAVE_END_X     (128 - WAVE_MARGIN)
#define WAVE_START_Y   WAVE_MARGIN  
#define WAVE_END_Y     (160 - WAVE_MARGIN)
#define WAVE_WIDTH     (WAVE_END_X - WAVE_START_X)   // 118
#define WAVE_HEIGHT    (WAVE_END_Y - WAVE_START_Y)   // 150
#define CENTER_X       (WAVE_START_X + WAVE_WIDTH / 2)   // 64
#define CENTER_Y       (WAVE_START_Y + WAVE_HEIGHT / 2)  // 80

#define VOLTAGE_COLOR  BLUE
#define CURRENT_COLOR  RED
#define GRID_COLOR     LIGHTBLUE

#define VOLTAGE_GAIN   1.0f
#define CURRENT_GAIN   0.5f

// ²¨ÐÎ»º³åÇø (ÊúÆÁ: 118¿í ¡Á 150¸ß)
#define BUFFER_WIDTH  118
#define BUFFER_HEIGHT 150

#define ADC_BUFFER_SIZE 2000

void LCD_UI_WaveForm(void);
void LCD_UI_Menu(uint16_t Mode);

#ifdef __cplusplus
}
#endif

#endif