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
			  U_alpha = vol;
			  U_beta = 0;
			
				svpwm();  
			
			  if(PWM_flag==1)
				{
					TIM8->CCR1 = *switchtime[0];
					TIM8->CCR2 = *switchtime[1];
					TIM8->CCR3 = *switchtime[2];
				}
				
				Theta += AddTheta; // 每次自加角度=2PI/R,R=fS/f,fs载波频率
					if (Theta >= (2 * M_PI)) Theta = 0;
				Ia=*switchtime[0]*3300/TIM_ARR;
				dac_set_voltage(1,*switchtime[0]*3300/TIM_ARR);
				dac_set_voltage(2,*switchtime[1]*3300/TIM_ARR);
		}
}

