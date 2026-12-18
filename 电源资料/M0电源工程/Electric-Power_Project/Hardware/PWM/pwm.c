#include "ti_msp_dl_config.h"
#include "ti/driverlib/dl_timera.h"
#include <stdint.h>
#include "pwm.h"

typedef uint32_t u32;
void PWM1_Out(float Duty)
{		
	u32 pulse = (1-Duty)* 1600;          
    DL_TimerA_setCaptureCompareValue(PWM_0_INST,pulse,GPIO_PWM_0_C0_IDX);
}

void PWM2_Out(float Duty)
{
	u32 pulse = (1-Duty)* 1600;
    DL_TimerA_setCaptureCompareValue(PWM_0_INST,pulse,GPIO_PWM_0_C1_IDX);
}

void PWM3_Out(float Duty)
{
	u32 pulse =(1-Duty)* 1600;
    DL_TimerA_setCaptureCompareValue(PWM_0_INST,pulse,GPIO_PWM_0_C2_IDX);
}
void PWM4_Out(float Duty)
{
	u32 pulse =(1-Duty)* 1600;
    DL_TimerA_setCaptureCompareValue(PWM_0_INST,pulse,GPIO_PWM_0_C3_IDX);
}
void PWM5_Out(float Duty)
{	
	u32 pulse = (1-Duty)* 1600;
    DL_TimerA_setCaptureCompareValue(PWM_1_INST,pulse,GPIO_PWM_1_C0_IDX);

}
void PWM6_Out(float Duty)
{
	u32 pulse = (1-Duty)* 1600;
    DL_TimerA_setCaptureCompareValue(PWM_1_INST,pulse,GPIO_PWM_1_C1_IDX);

}


//void CtrlPWM1Outputs(uint8_t mode)
//{
//	 if(mode==1)
//	 {
//		  // ����PWMͨ��
//			TIM_OC1PreloadConfig(TIM1, TIM_OCPreload_Enable);//Ԥװ��
//			TIM_OC2PreloadConfig(TIM1, TIM_OCPreload_Enable);
//			TIM_CtrlPWMOutputs(TIM1, ENABLE);  
//			PWM_flag1=1;
//	 }
//	 else
//	 {
//		  // �ر�����PWM����
//		  PWM_flag1=0;
//			TIM_OC1PreloadConfig(TIM1, TIM_OCPreload_Disable);//Ԥװ��
//			TIM_OC2PreloadConfig(TIM1, TIM_OCPreload_Disable);
//			TIM_CtrlPWMOutputs(TIM1, DISABLE);
//	 }
//}


//void CtrlPWM8Outputs(uint8_t mode)
//{
//	 if(mode==1)
//	 {
//		  // ����PWMͨ��
//			TIM_OC1PreloadConfig(TIM8, TIM_OCPreload_Enable);//Ԥװ��
//			TIM_OC2PreloadConfig(TIM8, TIM_OCPreload_Enable);
//			TIM_CtrlPWMOutputs(TIM8, ENABLE);  
//			PWM_flag2=1;
//	 }
//	 else
//	 {
//		  // �ر�����PWM����
//		  PWM_flag2=0;
//			TIM_OC1PreloadConfig(TIM8, TIM_OCPreload_Disable);//Ԥװ��
//			TIM_OC2PreloadConfig(TIM8, TIM_OCPreload_Disable);
//			TIM_CtrlPWMOutputs(TIM8, DISABLE);
//	 }
//}






