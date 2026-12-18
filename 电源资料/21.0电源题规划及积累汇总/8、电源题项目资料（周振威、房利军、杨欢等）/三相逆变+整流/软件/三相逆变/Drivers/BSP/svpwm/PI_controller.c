/************************************************
STM32H743 裸机开发
          HAL库版本
作者：ZhouA  VERSION 1.0
************************************************/
#include <stdint.h>
#include <math.h>
#include <arm_math.h>
#include <pi_controller.h>
#include <stdbool.h>

float32_t error_sum = 0;

/*------------------------------------------------- PI_control -----
|  函数:	PI_control (float32_t ref, float32_t real)
|
|  目的:	实现一个简单的PI控制器，根据参考值和实际值计算控制输出
|
|  参数:	[in]	float32_t ref: 参考值
|				  [in]	float32_t real: 实际值
|
|  返回:	控制输出
|
*-------------------------------------------------------------------*/
float PI_control(float32_t ref, float32_t real)  
{
	float32_t out, pi_error;

    // 计算误差
    pi_error = ref - real;
    error_sum += pi_error;

    /* 限制误差积分 */
    if (error_sum < _ERRORMIN)  
		{
        error_sum = _ERRORMIN;
    } 
		else if (error_sum > _ERRORMAX)  
		{
        error_sum = _ERRORMAX;
    }

    // 计算控制输出
    out = _K_p * pi_error + _K_i * error_sum;

    /* 限制输出 */
    if (out < _OUTMIN)  
		{
        out = _OUTMIN;
    } 
		else if (out > _OUTMAX) 
		{
        out = _OUTMAX;
    }

    return out;
}

/*------------------------------------------------- pid_init -----
|  函数:	pid_init (PID *pid, float k_p, float k_i, float k_d, const float u_max)
|
|  目的:	初始化PID控制器的参数
|
|  参数:	[in]	PID *pid: 指向PID结构体的指针
|				  [in]	float k_p: 比例增益
|				  [in]	float k_i: 积分增益
|				  [in]	float k_d: 微分增益
|				  [in]	const float u_max: 控制输出的最大值
|
|  返回:	无
|
*-------------------------------------------------------------------*/
void pid_init(PID *pid, float k_p, float k_i, float k_d, const float u_max) 
{
    pid->k_p = k_p;
    pid->k_i = k_i;
    pid->k_d = k_d;
    pid->u_max = u_max;
}

/*------------------------------------------------- pid_reset -----
|  函数:	pid_reset (PID *pid)
|
|  目的:		重置PID控制器的状态
|
|  参数:		[in]	PID *pid: 指向PID结构体的指针
|
|  返回:		无
|
*-------------------------------------------------------------------*/
void pid_reset(PID *pid) 
{
    pid->u_i = 0;
    pid->saturation_flag = false;
    pid->last_error = 0;
}

/*------------------------------------------------- pid_calc -----
|  函数:	pid_calc (PID *pid, float32_t ref, float32_t real)
|
|  目的:	根据参考值和实际值计算PID控制输出
|
|  参数:	[in]	PID *pid: 指向PID结构体的指针
|				  [in]	float32_t ref: 参考值
|				  [in]	float32_t real: 实际值
|
|  返回:	控制输出
|
*-------------------------------------------------------------------*/
float pid_calc(PID *pid, float32_t ref, float32_t real) 
{
    float32_t error = ref - real;
    
    // 如果没有进入饱和状态，则更新积分部分
    if (!pid->saturation_flag) 
		{
        pid->u_i += pid->k_i * error;
    }
    
    // 计算PID控制输出
    pid->u = pid->k_p * error + pid->u_i + pid->k_d * (error - pid->last_error);
    pid->last_error = error;

    // 限制控制输出，并设置饱和标志
    if (pid->u > pid->u_max) 
		{
        pid->u = pid->u_max;
        pid->saturation_flag = true;
    } 
		else if (pid->u < -pid->u_max) 
		{
        pid->u = -pid->u_max;
        pid->saturation_flag = true;
    } 
		else 
		{
        pid->saturation_flag = false;
    }
    return pid->u;
}
