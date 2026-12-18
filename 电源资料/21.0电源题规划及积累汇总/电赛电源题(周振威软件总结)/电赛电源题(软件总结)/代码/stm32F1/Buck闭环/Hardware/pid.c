/************************************************
STM32H743 裸机开发
          HAL库版本
作者：ZhouA  VERSION 1.0
************************************************/
#include "pid.h"
/******************************************************************************
		 函数说明：电压环初始化函数
		 入口数据：电压环PID结构体
		 返回值：  无
 *****************************************************************************/
void UPID_init(PID_TypeDef *p)
{
	p->kp = 1;
	p->ki = 0.301;
	p->kd = 0.100;
	p->initial_value = 20;
	p->L_different = 0;
	p->LL_different = 0;
}

/******************************************************************************
		 函数说明：计算PID控制器的输出值，根据当前值和设定值，以及PID控制器的参数，计算PID控制器的输出
		 入口数据：PID结构体
		 返回值：  PID的值
 *****************************************************************************/
float PID_count(PID_TypeDef *p)
{
	float value;
	p->different = p->initial_value - p->current_value;

	value = (p->different - p->L_different) * p->kp + p->different * p->ki + p->kd * (p->different - 2 * p->L_different + p->LL_different);

	p->LL_different = p->L_different;
	
	p->L_different = p->different;

	return value;
}
