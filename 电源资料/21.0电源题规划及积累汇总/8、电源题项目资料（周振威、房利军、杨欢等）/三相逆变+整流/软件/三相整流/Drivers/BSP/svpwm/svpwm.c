/************************************************
STM32H743 裸机开发
          HAL库版本
作者：ZhouA  VERSION 1.0
************************************************/
#include "arm_math.h"
#include <math.h>
#include <stdint.h>
#include <arm_const_structs.h>
#include "svpwm.h"

float U_alpha,U_beta,Theta;
float T_halfsample=1.0/32000.0;   // 半周期时间，16kHz的PWM频率
float counterfrequency=200000000; // 计数频率，系统时钟频率200MHz
float U_max=40;                   // 最大电压
uint16_t  *switchtime[3];

float t_a;
float t_b;
float t_c;

//开环
void svpwm(void)
{
    // 计算所在扇区
		uint8_t sector = Theta / _PIdiv3;
		// 计算参考电压的幅值
	  float U_ref = hypotf(U_alpha, U_beta);

		// 如果参考电压超过最大值，则限制在最大值
		if (U_ref > U_max)
		{
			U_ref = U_max;
		}

			// 计算参考电压的角度
		float angle = Theta - (sector * _PIdiv3);
		// 计算参考电压的百分比
		float U_ref_percent = (_SQRT3) * (U_ref / _U_DC);
		// 计算各时间段
		float t_1 = U_ref_percent * arm_sin_f32(_PIdiv3 - angle) * T_halfsample;
		float t_2 = U_ref_percent * arm_sin_f32(angle) * T_halfsample;
		float t_0 = T_halfsample - t_1 - t_2;
		float t_0_half = t_0 / 2;

		/* 定时器中断的开关时间值 */

		/* 上桥臂开关 */
		uint16_t ontime_t_0_half = (t_0_half)*counterfrequency;
		uint16_t ontime_value_1 = (t_0_half + t_1) * counterfrequency;
		uint16_t ontime_value_2 = (t_0_half + t_2) * counterfrequency;
		uint16_t ontime_value_3 = (t_0_half + t_1 + t_2) * counterfrequency;

		switch (sector)
		{
				/*					上桥臂开关时间分配			*/

				/* 扇区1 */
				case 0:
					switchtime[0] = &ontime_t_0_half;
					switchtime[1] = &ontime_value_1;
					switchtime[2] = &ontime_value_3;
					break;

				/* 扇区2 */
				case 1:
					switchtime[0] = &ontime_value_2;
					switchtime[1] = &ontime_t_0_half;
					switchtime[2] = &ontime_value_3;
					break;

				/* 扇区3 */
				case 2:
					switchtime[0] = &ontime_value_3;
					switchtime[1] = &ontime_t_0_half;
					switchtime[2] = &ontime_value_1;
					break;

				/* 扇区4 */
				case 3:
					switchtime[0] = &ontime_value_3;
					switchtime[1] = &ontime_value_2;
					switchtime[2] = &ontime_t_0_half;
					break;

				/* 扇区5 */
				case 4:
					switchtime[0] = &ontime_value_1;
					switchtime[1] = &ontime_value_3;
					switchtime[2] = &ontime_t_0_half;
					break;

				/* 扇区6 */
				case 5:
					switchtime[0] = &ontime_t_0_half;
					switchtime[1] = &ontime_value_3;
					switchtime[2] = &ontime_value_2;
					break;
			}
}

//闭环
void svpwm2(void) 
{
    const float ts = 1.0;

    // 计算各相电压
    float u1 = U_beta;
    float u2 = -0.8660254037844386 * U_alpha - 0.5 * U_beta;
    float u3 = 0.8660254037844386 * U_alpha - 0.5 * U_beta;
    float k_svpwm;

    // 计算所在扇区
    uint8_t sector = (u1 > 0.0) + ((u2 > 0.0) << 1) + ((u3 > 0.0) << 2);

    // 根据扇区进行处理
    if (sector == 5) 
    {
        float t4 = u3;
        float t6 = u1;
        float sum = t4 + t6;
        if (sum > ts) 
        {
            k_svpwm = ts / sum;
            t4 = k_svpwm * t4;
            t6 = k_svpwm * t6;
        }
        float t7 = (ts - t4 - t6) / 2;
        t_a = t4 + t6 + t7;
        t_b = t6 + t7;
        t_c = t7;
    } 
    else if (sector == 1) 
    {
        float t2 = -u3;
        float t6 = -u2;
        float sum = t2 + t6;
        if (sum > ts) 
        {
            k_svpwm = ts / sum;
            t2 = k_svpwm * t2;
            t6 = k_svpwm * t6;
        }
        float t7 = (ts - t2 - t6) / 2;
        t_a = t6 + t7;
        t_b = t2 + t6 + t7;
        t_c = t7;
    } 
    else if (sector == 3) 
    {
        float t2 = u1;
        float t3 = u2;
        float sum = t2 + t3;
        if (sum > ts) 
        {
            k_svpwm = ts / sum;
            t2 = k_svpwm * t2;
            t3 = k_svpwm * t3;
        }
        float t7 = (ts - t2 - t3) / 2;
        t_a = t7;
        t_b = t2 + t3 + t7;
        t_c = t3 + t7;
    } 
    else if (sector == 2) 
    {
        float t1 = -u1;
        float t3 = -u3;
        float sum = t1 + t3;
        if (sum > ts) 
        {
            k_svpwm = ts / sum;
            t1 = k_svpwm * t1;
            t3 = k_svpwm * t3;
        }
        float t7 = (ts - t1 - t3) / 2;
        t_a = t7;
        t_b = t3 + t7;
        t_c = t1 + t3 + t7;
    } 
    else if (sector == 6) 
    {
        float t1 = u2;
        float t5 = u3;
        float sum = t1 + t5;
        if (sum > ts) 
        {
            k_svpwm = ts / sum;
            t1 = k_svpwm * t1;
            t5 = k_svpwm * t5;
        }
        float t7 = (ts - t1 - t5) / 2;
        t_a = t5 + t7;
        t_b = t7;
        t_c = t1 + t5 + t7;
    } 
    else if (sector == 4) 
    {
        float t4 = -u2;
        float t5 = -u1;
        float sum = t4 + t5;
        if (sum > ts) 
        {
            k_svpwm = ts / sum;
            t4 = k_svpwm * t4;
            t5 = k_svpwm * t5;
        }
        float t7 = (ts - t4 - t5) / 2;
        t_a = t4 + t5 + t7;
        t_b = t7;
        t_c = t5 + t7;
    }
}

void svpwm3(float U_alpha, float U_beta, PWM_DutyCycles *duty_cycles) 
{
    // 计算矢量角度和幅值
    float U_ref = sqrtf(U_alpha * U_alpha + U_beta * U_beta);
    float angle = atan2f(U_beta, U_alpha);

    // 定义扇区
    int sector = 0;
    if (angle >= 0 && angle < M_PI / 3) {
        sector = 1;
    } else if (angle >= M_PI / 3 && angle < 2 * M_PI / 3) {
        sector = 2;
    } else if (angle >= 2 * M_PI / 3 && angle < M_PI) {
        sector = 3;
    } else if (angle >= -M_PI && angle < -2 * M_PI / 3) {
        sector = 4;
    } else if (angle >= -2 * M_PI / 3 && angle < -M_PI / 3) {
        sector = 5;
    } else if (angle >= -M_PI / 3 && angle < 0) {
        sector = 6;
    }

    // 计算占空比
    float T1, T2, T0;
    float sqrt3 = sqrtf(3.0f);
    float Vdc = 1.0f;  // 直流母线电压

    switch (sector) {
        case 1:
            T1 = sqrt3 * U_ref * sinf(M_PI / 3 - angle) / Vdc;
            T2 = sqrt3 * U_ref * sinf(angle) / Vdc;
            break;
        case 2:
            T1 = sqrt3 * U_ref * sinf(angle - M_PI / 3) / Vdc;
            T2 = sqrt3 * U_ref * sinf(2 * M_PI / 3 - angle) / Vdc;
            break;
        case 3:
            T1 = sqrt3 * U_ref * sinf(angle - 2 * M_PI / 3) / Vdc;
            T2 = sqrt3 * U_ref * sinf(M_PI - angle) / Vdc;
            break;
        case 4:
            T1 = sqrt3 * U_ref * sinf(-angle - M_PI) / Vdc;
            T2 = sqrt3 * U_ref * sinf(-2 * M_PI / 3 - angle) / Vdc;
            break;
        case 5:
            T1 = sqrt3 * U_ref * sinf(-2 * M_PI / 3 - angle) / Vdc;
            T2 = sqrt3 * U_ref * sinf(-M_PI / 3 - angle) / Vdc;
            break;
        case 6:
            T1 = sqrt3 * U_ref * sinf(-M_PI / 3 - angle) / Vdc;
            T2 = sqrt3 * U_ref * sinf(-angle) / Vdc;
            break;
    }

    T0 = 1.0f - T1 - T2;

    // 计算PWM占空比
    float Ta, Tb, Tc;

    switch (sector) {
        case 1:
            Ta = T1 + T2 + T0 / 2;
            Tb = T2 + T0 / 2;
            Tc = T0 / 2;
            break;
        case 2:
            Ta = T1 + T0 / 2;
            Tb = T1 + T2 + T0 / 2;
            Tc = T0 / 2;
            break;
        case 3:
            Ta = T0 / 2;
            Tb = T1 + T2 + T0 / 2;
            Tc = T2 + T0 / 2;
            break;
        case 4:
            Ta = T0 / 2;
            Tb = T1 + T0 / 2;
            Tc = T1 + T2 + T0 / 2;
            break;
        case 5:
            Ta = T2 + T0 / 2;
            Tb = T0 / 2;
            Tc = T1 + T2 + T0 / 2;
            break;
        case 6:
            Ta = T1 + T2 + T0 / 2;
            Tb = T0 / 2;
            Tc = T1 + T0 / 2;
            break;
    }

    // 赋值占空比
    duty_cycles->t_a = Ta;
    duty_cycles->t_b = Tb;
    duty_cycles->t_c = Tc;
}

float sinevalue;
float cosinevalue;

// Clarke 变换
void clarke_transform(float I_a, float I_b, float* I_alpha, float* I_beta) 
{
    *I_alpha = I_a;
    *I_beta = (I_a + 2 * I_b) / sqrtf(3.0f);
}

// Park 变换
void park_transform(float I_alpha, float I_beta, float theta, float* I_d, float* I_q) 
{
    float sin_theta = sinf(theta);
    float cos_theta = cosf(theta);
    *I_d = I_alpha * cos_theta + I_beta * sin_theta;
    *I_q = -I_alpha * sin_theta + I_beta * cos_theta;
}

// 逆 Park 变换
void inv_park_transform(float U_d, float U_q, float theta, float* U_alpha, float* U_beta) 
{
    float sin_theta = sinf(theta);
    float cos_theta = cosf(theta);
    *U_alpha = U_d * cos_theta - U_q * sin_theta;
    *U_beta = U_d * sin_theta + U_q * cos_theta;
}

// 计算正弦和余弦
void compute_sin_cos(float theta, float* sine, float* cosine) 
{
    *sine = sinf(theta);
    *cosine = cosf(theta);
}

void pll_init(PLL *pll, float initial_phase, float initial_freq, float Kp, float Ki) 
{
    pll->phase = initial_phase;
    pll->freq = initial_freq;
    pll->Kp = Kp;
    pll->Ki = Ki;
    pll->integrator = 0.0f;
}

void pll_update(PLL *pll, float alpha, float beta, float dt) 
{
    // 计算相位误差
    float error = atan2f(beta, alpha) - pll->phase;

    // 确保相位误差在-π到π之间
    if (error > PI) {
        error -= 2 * PI;
    } else if (error < -PI) {
        error += 2 * PI;
    }

    // 更新积分器
    pll->integrator += error * dt;

    // 计算相位调整量
    float adjustment = pll->Kp * error + pll->Ki * pll->integrator;

    // 更新频率
    pll->freq += adjustment;

    // 更新相位
    pll->phase += pll->freq * dt;

    // 确保相位在0到2π之间
    if (pll->phase >= 2 * PI) {
        pll->phase -= 2 * PI;
    } else if (pll->phase < 0) {
        pll->phase += 2 * PI;
    }
}

void get_sin_cos(PLL *pll, float* sine, float* cosine) 
{
    *sine = sinf(pll->phase);
    *cosine = cosf(pll->phase);
}

