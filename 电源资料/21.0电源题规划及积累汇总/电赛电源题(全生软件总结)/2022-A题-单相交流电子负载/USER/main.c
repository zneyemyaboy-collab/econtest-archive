#include "sys.h"
#include "delay.h"
#include "usart.h"
#include "led.h"
#include "pwm.h"
#include "OLED.h"
#include "beep.h"
#include "key.h"
#include "adc.h"
#include "spwm.h"
#include "DMA_PWM.h"
#include "User_ADC.h"
#include "Matrix_pwm.h"
#include "dac.h"
#include "timer.h"
#include "lcd.h"
#include "pid.h"
#include "pfc.h"

extern uint32_t spwm_data[SPWM_POINTS];
extern uint32_t ADC_VOL[6];
uint16_t iii=0;

uint32_t spwm_dcac[400];

u8 Keynum,mode=1,flag_acdc=0,pf_mode=0;
u8 flag_dcac=0;
float32_t Adcvol=0;
float PWM_Duty=0.5;

float32_t uref = 3.3f / 4095.0f; 
SOGI_PLL_DATA_DEF SOGI_U;
float32_t cos_vol;

float i_set;
float PF=1.0;                      //功率因数控制
float I_RMS,Uirms;
float duty1,duty2,duty3,acdc_ipwm;                       //占空比控制
const float max=0.8;
PID_TypeDef DC_AC_loop;

/*整流*/
uint16_t Vac,Iac,Vo;  
float32_t Vacg,Iacg,Vog;

#define value_2pi 2.0f * 3.1415926

/*自定义函数区域*/ 
void Master_Slave_PWM_Init(void);
float cac_rms(float x);
int main(void)
{ 
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
	delay_init(168);  //初始化延时函数
	uart_init(115200);	
	LED_Init();				//初始化LED端口 
	BEEP_Init();      //初始化蜂鸣器端口
	KEY_Init();       //初始化与按键连接的硬件接口	
	OLED_Init();
	
	Dac_Init();
	TIM6_Configuration();
	
	TIM1_PWM_Init(8400-1,1-1);//向上对齐
	TIM8_PWM_Init(8400-1,1-1);//向上对齐
	
//	TIM4_PWM_Init(2100-1,1-1);//这个是中央对齐

	ADC123_Init();

	IPID_init(&DC_AC_loop);
	sogi_pll_init(&SOGI_U,50*value_2pi,0.00005f);

		OLED_Printf(70,0,OLED_6X8,"mode:L");
	while(1)
	{
		
		Keynum=KEY_Scan(0);
			
		if(Keynum==KEY1_PRES)
				{			
					
						 mode++;
						 mode%=3;
				}
				if(mode==0)//开关界面
				{
						if(Keynum==KEY5_PRES)//开启逆变整流
						{
						OLED_Printf(70,0,OLED_6X8,"mode:C");							
							pf_mode=1;
						}
						if(Keynum==KEY2_PRES)//开启整流逆变
						{
						OLED_Printf(70,0,OLED_6X8,"mode:L");	
							pf_mode=0;
						}
				}
				if(mode==1)//开关界面
				{
					
						if(Keynum==KEY5_PRES)//开启逆变整流
						{
							flag_dcac=1;
							flag_acdc=1;

						  TIM_CtrlPWMOutputs(TIM8, ENABLE);
							TIM_CtrlPWMOutputs(TIM1, ENABLE);
						}
					if(Keynum==KEY3_PRES)//关闭整流逆变
						{
							flag_acdc=0;
							flag_dcac=0;
							TIM_CtrlPWMOutputs(TIM8, DISABLE);
							TIM_CtrlPWMOutputs(TIM1, DISABLE);
						}
				}
				if(mode==2)//调制功率因数
				{
						
					if(PF>=1)
					{PF=1;}
					if(PF<=0.01)
					{PF=0.01;}
					if(Keynum==KEY2_PRES&&PF<=0.99)
						{
							PF+=0.05;
						}
						if(Keynum==KEY3_PRES)
						{
							PF-=0.1;
						}
						if(Keynum==KEY4_PRES&&PF<=0.88)
						{
							PF+=0.1;
						}		
						if(Keynum==KEY5_PRES)
						{
							PF-=0.05;
						}	
				}

			
		

			
				

			OLED_Printf(70,10,OLED_6X8,"ac_dc:%d ",flag_acdc);
			OLED_Printf(70,20,OLED_6X8,"dc_ac:%d ",flag_dcac);		
			OLED_Printf(70,30,OLED_6X8,"PF:%.2f",PF);
			OLED_Printf(70,40,OLED_6X8,"duty3:%.2f",duty3);	
				OLED_Printf(70,50,OLED_6X8,"mode:%d",mode);	
			
				OLED_Printf(0,50,OLED_6X8,"iset:%.2f ",i_set);
			OLED_Printf(0,40,OLED_6X8,"duty1:%.2f ",duty1);
			OLED_Printf(0,30,OLED_6X8,"duty2:%.2f ",duty2);
			OLED_Printf(0,10,OLED_6X8,"Uirms:%.2f",Uirms);
			OLED_Printf(0,0,OLED_6X8,"I_RMS:%.2f",I_RMS);		
			OLED_Printf(0,20,OLED_6X8,"Uorms:%.2f",Vog);	
			OLED_Update();
			}
}




/*************************************中断函数************************************/
void TIM6_DAC_IRQHandler(void)
{
	static u8 count=0;
	float c;
	static	uint16_t j=0;
    if (TIM_GetITStatus(TIM6, TIM_IT_Update) != RESET)
    {
			  Vac = ADC_GetConversionValue(ADC1);// 获取交流电压
        Iac = ADC_GetConversionValue(ADC2);// 获取交流电流
        Vo = ADC_GetConversionValue(ADC3); // 获取母线电压
					
			//GPIO_ToggleBits(GPIOC,GPIO_Pin_12);
		
				// 计算电流电压实际值
				 Vacg = (Vac * uref - 1.65) * 40.06/24.11*29.5;//实时交流电压
				 Iacg = (Iac * uref - 1.65) * 4.8363;//实时交流电流
				 Vog = cac_rms((Vo * uref - 1.65) *40.63);//母线电压
								
				Uirms=cac_rms_Ui(Vacg);
				I_RMS=cac_rms_I(Iacg);
			
			//逆变控制前级电流			
				DC_AC_loop.current_value=I_RMS;//实际值；；目标值是2A
			  duty3+=PID_count(&DC_AC_loop);	
			//限幅
				if(duty3>0.9)
					duty3=0.9;
				else if(duty3<0.1)
					duty3=0.1;	
				
			//锁相
				if(PF<1&&pf_mode==0)
				{
					spll_sogi_PF(&SOGI_U,Vacg,PF-0.013,pf_mode);
				}
				if(PF<1&&pf_mode==1)
				{
					spll_sogi_PF(&SOGI_U,Vacg,PF+0.023,pf_mode);
				}
				if(PF==1)	
				spll_sogi_PF(&SOGI_U,Vacg,PF,pf_mode);
				
				cos_vol = arm_cos_f32(SOGI_U.theta);//得出电网交流相位
		
				
				
				i_set =pi_func(&vloop_pi, 50,Vog);
				acdc_ipwm =( Vacg-(cos_vol*i_set-Iacg)*10)/Vog;
				
				
				if(acdc_ipwm>=0.95)
				acdc_ipwm = 0.95;
			  else if(acdc_ipwm<=-0.95)
				acdc_ipwm = -0.95;
		
        duty1 = (1.0f + acdc_ipwm) * 0.5f;
        duty2 = (1.0f - acdc_ipwm) * 0.5f;
								

				//整流输出
				if(flag_acdc==1)
				{
				PWM1_Out(duty1);
				PWM2_Out(duty2);				
				}
				
				//逆变控制
				if(flag_dcac==1)
				{
				PWM5_Out(0.5+duty3*0.5*cos_vol);
				PWM6_Out(0.5-duty3*0.5*cos_vol); 
				}
				

				//DAC_SetChannel2Data(DAC_Align_12b_R,2048+g_acdc_ctrlpar.sintheta*2048);//锁相检查
				
				//DAC_SetChannel1Data(DAC_Align_12b_R,2048+cos_vol*2047);
//				DAC_SetChannel2Data(DAC_Align_12b_R,4000*duty1);

        TIM_ClearITPendingBit(TIM6, TIM_IT_Update); // 清除中断标志
    }
}

				
