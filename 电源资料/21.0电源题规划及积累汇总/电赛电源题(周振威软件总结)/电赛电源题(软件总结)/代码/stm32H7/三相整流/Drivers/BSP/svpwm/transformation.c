/************************************************
STM32H743 裸机开发
          HAL库版本
作者：ZhouA  VERSION 1.0
************************************************/
#include <stdint.h>
#include <arm_math.h>
#include "transformation.h"

float32_t sinevalue;
float32_t cosinevalue;

/*------------------------------------------------- Transformation -----
|  函数:	transform (float32_t current_a, float32_t current_b, float32_t theta)
|
|  作用:	接受测量电流 Ia 和 Ib（不需要 Ic，因为 Ia + Ib + Ic = 0）
|				  和角度 theta 来进行 Clarke 和 Park 变换
|
|  参数:	[in]	float32_t current_a: 测量的 Ia
|				  [in]	float32_t current_b: 测量的 Ib
|				  [in]	float32_t theta: 测量的 Theta
|
|  返回:  此函数将 Clarke 和 Park 变换结合，用于将静止的两相电流
|				  转换为旋转参考系下的两相电流。旋转参考系中的 Iq 分量
|				  用于产生转矩。
*-------------------------------------------------------------------*/
void transform(float32_t current_a, float32_t current_b, float32_t theta,float32_t *current_Iq,float32_t *current_Id) 
{

	float32_t current_alpha, current_beta;

	/* Park 变换 */
	/* 计算 I_alpha 和 I_beta */
	arm_clarke_f32(current_a, current_b, &current_alpha, &current_beta);

	/* 计算 Park 变换所需的正弦和余弦值 */
	arm_sin_cos_f32(theta, &sinevalue, &cosinevalue);

	/* Park 变换 */
	/* 计算 Id 和 Iq */
	arm_park_f32(current_alpha, current_beta, current_Id, current_Iq, sinevalue, cosinevalue);

}
