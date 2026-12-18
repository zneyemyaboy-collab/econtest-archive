#ifndef _SPWM_H
#define _SPWM_H

#include "sys.h"

#define PI 3.1415926f

void TIM8_SPWM_Init(uint32_t arr, uint32_t psc);   // 初始化定时器8
void get_sin_tab1(uint16_t point, uint16_t maxnum);// 生成正弦波数据
void PWM_SetCompare(uint16_t Compare);             // 设置占空比
void CtrlPWM8Outputs(uint8_t mode);                // 控制定时器输出
void DeadTime_Set(uint16_t ccr, uint8_t dtg);      // 设置死区时间
void INT_TIM2_Config(void);    

void TIM1_SPWM_Init(uint32_t arr, uint32_t psc);
void CtrlPWM1Outputs(uint8_t mode);

extern  uint8_t PWM_flag;
extern TIM_HandleTypeDef htim8;
#endif

