#include "IRQ_task.h"
#include "DAC.h"
#include "ADC.h"
#include "timer.h"

float AddTheta=2*M_PI/320;   //开环弧度制

PLL pll;
PID pid_controller_d;
PID pid_controller_q;
SOGI_PLL_DATA_DEF PFC;

float Ud=0.0;
float Uq=20.0;

float Ia,Ib,Ua,Ub,Uc,Uab,Ubc;

float Id_real,Iq_real;

float Id_ref=0;
float Iq_ref=1;

float current_max=2;

float dt=1/16000;

uint16_t PWM_flag=0;

PWM_DutyCycles times;

float vacgs;

/*************************************中断函数************************************/
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) //hal中断处理函数
{
	  if (htim->Instance == TIM2)
    {
			  // 开环
//			  U_alpha=10;
//			  U_beta=20;
//			
//				svpwm();  
//			  if(PWM_flag==1)
//				{
//					TIM8->CCR1 = *switchtime[0];
//					TIM8->CCR2 = *switchtime[1];
//					TIM8->CCR3 = *switchtime[2];
//				}
//				
//				Theta += AddTheta; // 每次自加角度=2PI/R,R=fS/f,fs载波频率
//					if (Theta >= (2 * M_PI)) Theta = 0;
//				
//				dac_set_voltage(1,*switchtime[0]*3300/TIM_ARR);
//				dac_set_voltage(2,*switchtime[1]*3300/TIM_ARR);
			
       
//		    // 闭环控制			
//			  // 获取电流测量值
//				float I_alpha, I_beta;
//				
//				Ia = (adc_get_result(ADC_CHANNEL_17) / 4095.0)*4.0f-2.0f;
//				Ib = (adc_get_result(ADC_CHANNEL_14) / 4095.0)*4.0f-2.0f;
//				
//				 // 进行Clarke变换
//        clarke_transform(Ia, Ib, &I_alpha, &I_beta);

//        spll_sogi_func(&PFC, Ia/2*31.4);
//				
//        // 进行Park变换
//        park_transform(I_alpha, I_beta, PFC.theta, &Id_real, &Iq_real);

//				 // 使用 PID 控制器计算 Ud 和 Uq
//        Ud = PI_control(Id_ref, Id_real);
//        Uq = PI_control(Iq_ref, Iq_real);				
//				
//				// 反 Park 变换
//				inv_park_transform(Ud, Uq, PFC.theta ,&U_alpha ,&U_beta);
//				
//				Uab = (adc_get_result(ADC_CHANNEL_17) / 65535.0)*1.0f;
//				Ubc = (adc_get_result(ADC_CHANNEL_14) / 65535.0)*1.0f;

//        spll_sogi_func(&PFC, Uab*31.2);
//				
//				float Uab_angle = PFC.theta; // U_ab 的相位（度）
//        float Ubc_angle = Uab_angle+PI*2/3; // U_bc 的相位（度）
//		
//		    // 计算瞬时相电压 U_a, U_b, U_c
//				Ua = Uab * cos(Uab_angle);
//				Ub = Uab * cos(Uab_angle + 2 * PI / 3);
//				Uc = Uab * cos(Uab_angle - 2 * PI / 3);

//        /* 计算 U_alpha 和 U_beta */
//      	arm_clarke_f32(Ua, Ub, &U_alpha, &U_beta);
//				
//				// SVPWM 调制
//				svpwm2();
//	
//	
//				if(PWM_flag==1)
//				{
//					TIM8->CCR1 = t_a * TIM_ARR;
//					TIM8->CCR2 = t_b * TIM_ARR;
//					TIM8->CCR3 = t_c * TIM_ARR;
//				}
//				
//				// 设置 DAC 电压
//				dac_set_voltage(1, t_a * 3300);
//				dac_set_voltage(2, t_b * 3300);

//          // 获取相电压Ua和Ub
//					float Ua = (adc_get_result(ADC_CHANNEL_17) / 4095.0) * 2.0f - 1.0f;
//					float Ub = (adc_get_result(ADC_CHANNEL_14) / 4095.0) * 2.0f - 1.0f;

//					// 计算第三相电压Uc
//					float Uc = - (Ua + Ub);

//					// 计算参考电压矢量的幅值和角度
//					float Vref = sqrt(Ua * Ua + Ub * Ub + Ua * Ub);
//					float theta = atan2(sqrt(3.0f) * (Ub - Uc), (Ua - Ub - Uc));

//					// 确定扇区
//					int sector = ((int)(theta / (M_PI / 3.0f))) % 6;

//					// 计算作用时间T1、T2和T0
//					float Ts = 0.0000625f; // 假设PWM周期为62.5μs
//					float Udc = 40.0f; // 假设直流母线电压为40V
//					float T1 = Ts * (sqrt(3.0f) / Udc) * Vref * sin(M_PI / 3.0f - theta);
//					float T2 = Ts * (sqrt(3.0f) / Udc) * Vref * sin(theta);
//					float T0 = Ts - T1 - T2;

//					if (PWM_flag == 1)
//					{
//							TIM8->CCR1 = (uint32_t)((T1 / Ts) * TIM8->ARR); // 使用正确的定时器寄存器设置占空比
//							TIM8->CCR2 = (uint32_t)((T2 / Ts) * TIM8->ARR);
//							TIM8->CCR3 = (uint32_t)((T0 / Ts) * TIM8->ARR);
//					}

//					// 设置DAC电压
//					dac_set_voltage(1, (uint16_t)(T0 * 3300.0f / Ts));
//					dac_set_voltage(2, (uint16_t)(T1 * 3300.0f / Ts));
        U_alpha=0;
			  U_beta=20;

        Ia=Ua = (adc_get_result(ADC_CHANNEL_14) / 4096.0)*2.0f-1.0f;
				spll_sogi_func(&PFC, Ua*61.4);
				
				if(PFC.theta-PI/6>=0) Theta = PFC.theta-PI/6; // U_ab 的相位（度）
				else  Theta = PFC.theta-PI/6+2*PI;
					
        svpwm();  
				
			  if(PWM_flag==1)
				{
					TIM8->CCR1 = *switchtime[0];
					TIM8->CCR2 = *switchtime[1];
					TIM8->CCR3 = *switchtime[2];
				}
					
				dac_set_voltage(1,*switchtime[0]*3300/TIM_ARR);
				dac_set_voltage(2,*switchtime[1]*3300/TIM_ARR);
		}
}

