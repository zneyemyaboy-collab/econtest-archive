#ifndef __ENCODER_H
#define __ENCODER_H

#include "main.h"

extern int16_t EncodeNum;

void Encoder_TIM5_Init(void);
void Encoder_KEY_Init(void);
int32_t Encoder_GetPosition(void);
int32_t Encoder_GetPosition_2(void);
int32_t Encoder_GetSpeed(void);
uint8_t	Encoder_KEY_Scan(void);

#endif
