#ifndef __PID_H
#define __PID_H

#include "sys.h"

typedef struct _PID
{
	float kp;								        // 输入比例
	float ki;								        // 输入积分
	float kd;								        // 输入微分
	float initial_value;					  // 初始输出电压（AD采样值）//用于校准给定输出电压;默认160
	float current_value;					  // 当前值
	float different, L_different, LL_different; // 误差值,EK,EK-1,EK-2
} PID_TypeDef;


float PID_count(PID_TypeDef *p); //PID算法
void UPID_init(PID_TypeDef *p);      //初始化电压环数据

#endif
