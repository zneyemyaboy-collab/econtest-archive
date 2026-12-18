#ifndef __SPWM_H
#define __SPWM_H
#include "sys.h"

#define PI 3.1415926f
#define MAXNUM 8400//占空比最大值
 
extern float Am;   //调制深度
extern uint16_t sinData[400];

void TIM1_SPWM_Init(u32 arr, u32 psc);
void get_sin_tab1( uint16_t point, uint16_t maxnum );//生成spwm波数组
void PWM_SetCompare1(uint16_t Compare1);//通道一

#endif

