#ifndef __PWM_H
#define __PWM_H

void PWM_Init(void);

void PWM_SetCompare1(uint16_t Compare);
void PWM_SetCompare2(uint16_t Compare);

void PWM_Capture_ASRPRO_Init(void);

uint32_t PWM_GetDuty(void);
uint32_t PWM_GetFreq(void);

uint16_t PWM_GetFreq_2(void);
uint32_t PWM_GetDuty_2(void);
#endif
