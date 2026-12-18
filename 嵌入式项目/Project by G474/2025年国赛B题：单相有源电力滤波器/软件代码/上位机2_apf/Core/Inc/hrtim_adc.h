
#ifndef __HRTIM_ADC_H
#define __HRTIM_ADC_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32g4xx_hal.h"

void HRTIM_ADC_Simple_Init(void);
void HRTIM_ADC_Simple_Start(void);
void HRTIM_ADC_Simple_Stop(void);
uint32_t HRTIM_ADC_Simple_GetValue(uint8_t channel);

#ifdef __cplusplus
}
#endif

#endif

