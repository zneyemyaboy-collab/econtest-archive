#include "pid.h"

// 函数：初始化PID参数
// 输入参数: 结构体指针
// 返回 ；无
void PID_init(PID_TypeDef *p)
{
	p->kp = 1;
	p->ki = 0.001;
	p->kd = 0.000;
	p->initial_value = 24;
	p->L_different = 0;
	p->LL_different = 0;
}

// 函数：初始化VB_PID参数
void VB_PID_init(PID_TypeDef *p)
{
	p->kp = 1;
	p->ki = 0.001;
	p->kd = 0.000;
	p->initial_value = 2;
	p->L_different = 0;
	p->LL_different = 0;
}

// 函数：计算PID值
// 输入参数 ：结构体指针
// 返回 ：PID值
float32_t PID_count(PID_TypeDef *p)
{
	float32_t value;
	p->different = p->initial_value - p->current_value;

	value = (p->different - p->L_different) * p->kp + p->different * p->ki + p->kd * (p->different - 2 * p->L_different + p->LL_different);

	p->LL_different = p->L_different;
	
	p->L_different = p->different;

	return value;
}
