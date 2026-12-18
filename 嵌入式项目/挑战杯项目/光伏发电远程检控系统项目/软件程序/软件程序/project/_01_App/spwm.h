#ifndef __SPWM_H
#define __SPWM_H

#include "User_header.h"


#define Wave_Max_len 40000
#define Wave_len	(Wave_Max_len/50) //50hz

extern u16 Wave_data[Wave_len];
//extern u16 Wave_len;

void TIM1_PWM_Init(u32 arr,u32 psc,u16 deadtime);
void Change_Fre(u16 fre);
void Get_Wave(void);



#endif

