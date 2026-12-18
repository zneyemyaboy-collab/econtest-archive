#ifndef _SPWM_H
#define _SPWM_H

#include "sys.h"

#define PI 3.1415926f
#define SIN_TAB_SIZE  400

void TIM8_SPWM_Init(uint32_t arr, uint32_t psc);   // 初始化定时器8
void get_sin_tab(uint16_t point, uint16_t maxnum); // 生成正弦波数据
void PWM_SetCompare(uint16_t Compare);             // 设置占空比
void CtrlPWM8Outputs(uint8_t mode);                // 控制定时器输出
void DeadTime_Set(uint16_t ccr, uint8_t dtg);      // 设置死区时间

extern uint16_t sin_tab[SIN_TAB_SIZE ]; // 声明正弦波数据数组

#endif

