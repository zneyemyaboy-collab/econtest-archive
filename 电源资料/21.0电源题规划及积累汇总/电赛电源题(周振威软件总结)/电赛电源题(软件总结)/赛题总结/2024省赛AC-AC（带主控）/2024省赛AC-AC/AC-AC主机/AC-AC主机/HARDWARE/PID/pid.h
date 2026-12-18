#ifndef __PID_H__
#define __PID_H__

#include "sys.h"
#include "arm_math.h"

typedef struct _PID
{
	float32_t kp;								        // 输入比例
	float32_t ki;								        // 输入积分
	float32_t kd;								        // 输入微分
	float32_t initial_value;					  // 初始输出电压（AD采样值）//用于校准给定输出电压;默认160
	float32_t current_value;					  // 当前值
	float32_t different, L_different, LL_different; // 误差值,EK,EK-1,EK-2
} PID_TypeDef;


float32_t PID_count(PID_TypeDef *p); //PID算法
void UPID_init(PID_TypeDef *p);      //初始化电压环数据
void IPID_init(PID_TypeDef *p);      //初始化电流环数据

#endif // __PI_H__
