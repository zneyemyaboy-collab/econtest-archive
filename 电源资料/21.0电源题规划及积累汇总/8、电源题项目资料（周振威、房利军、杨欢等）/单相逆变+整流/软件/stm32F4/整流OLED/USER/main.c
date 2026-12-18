/*************************************头文件************************************/
//系统头文件
#include "sys.h"
#include "usart.h"
#include "delay.h"
//算法头文件
#include "pfc.h"
#include "pid.h"
#include "math.h"
#include "arm_math.h"
//外设头文件
#include "led.h"
#include "key.h"
#include "DAC.h"
#include "ADC.h"
#include "spwm.h"
#include "OLED.h"

/************************************变量定义***********************************/
SOGI_PLL_DATA_DEF spll_data;

float32_t uref= 3.3f / 4095.0f;
const float32_t max=0.8;

uint16_t Vac,Iac,Vo;  
float32_t Vacg,Iacg,Vog;

float32_t Cos_wave_u = 0;              //余弦波形的值

u16 Mid_Value = 4200;              //计数器中间值  8400/2 

float32_t D1;
float32_t D2;

float32_t K_iac = 4.906;
float32_t K_vo = 40.41;

uint8_t Key_val=0;

float32_t PF=1.0;                      //功率因数控制
uint8_t PFC_mode=0;
/************************************函数定义***********************************/
void Init_ALL(void);           //初始化外设
void Init_data(void);          //初始化所有数据
void Menu_Show(void);          //屏幕显示
void Key_Control(void);

/*************************************主函数************************************/
int main(void)
{
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
    delay_init(168);    
    Init_ALL();
		Init_data();
    while (1)
    {
        Key_Control();
			  Menu_Show();
			  delay_ms(20);
	  }
}
/*************************************其他函数************************************/
//外设初始化
void Init_ALL()
{
    KEY_Init();                           //初始化按键
    OLED_Init();	                        //初始化OLED屏幕
	  TIM1_SPWM_Init(8399,0);               //初始化定时器1
    ADC123_Init();                        //初始化ADC
    Dac_Init();  
}
//数据初始化
void Init_data()
{
	  sogi_pll_init(&spll_data, 50 * value_2pi, 0.00005f); // 锁相环初始化
}
//按键控制
void Key_Control()
{
		Key_val=KEY_Scan(0);
	  if(Key_val==1) CtrlPWM1Outputs(1);
	  if(Key_val==2) CtrlPWM1Outputs(0);
		if(Key_val==3) {if(PF<1) PF+=0.01;}
	  if(Key_val==4) {if(PF>0) PF-=0.01;}
	  if(Key_val==5) {if(PFC_mode==0) PFC_mode=1; else if(PFC_mode==1) PFC_mode=0;}
}
//屏幕显示
void Menu_Show(void)
{
		OLED_Printf(1,1,"PWM:%d",PWM_flag);
	  OLED_Printf(2,1,"PF:%.2f",PF);
	  OLED_Printf(3,1,"mode:%d",PFC_mode);
}

/************************************中断函数***********************************/
void TIM1_UP_TIM10_IRQHandler()
{
    if (TIM_GetITStatus(TIM1, TIM_IT_Update) != RESET)
    {
        Vac = ADC_GetConversionValue(ADC1);// 获取交流电压
        Iac = ADC_GetConversionValue(ADC2);// 获取交流电流
        Vo = ADC_GetConversionValue(ADC3); // 获取母线电压
			
        // 计算电流电压实际值
				g_acdc_ctrlpar.vac = Vacg = (Vac * uref - 1.65) * 31.2;              //交流电压
				g_acdc_ctrlpar.iac = Iacg = (Iac * uref - 1.65) * K_iac;             //交流电流
				g_acdc_ctrlpar.vbus = Vog = cac_rms((Vo * uref - 1.65) * K_vo);      //母线电压
				
			  // 计算电流电压角度
			  spll_sogi_PF(&spll_data, Vacg, PF, PFC_mode);	
				g_acdc_ctrlpar.sintheta = Cos_wave_u = arm_cos_f32(spll_data.theta);
				
		    //控制逻辑
				g_acdc_ctrlpar.ctrl_vol = acdc_bidirect_ctrl(&g_acdc_ctrlpar, g_acdc_ctrlpar.vbus);
				
				if(g_acdc_ctrlpar.ctrl_vol>=max)
				g_acdc_ctrlpar.ctrl_vol=max;
			  else if(g_acdc_ctrlpar.ctrl_vol<=-max)
				g_acdc_ctrlpar.ctrl_vol = -max;
		
        D1 = (1.0f + g_acdc_ctrlpar.ctrl_vol) * 0.5f;
        D2 = (1.0f - g_acdc_ctrlpar.ctrl_vol) * 0.5f;
				
				TIM1->CCR1 = D1*Mid_Value*2;
				TIM1->CCR2 = D2*Mid_Value*2;
				
				Dac_Set_Vol(D1*3300,1);
				Dac_Set_Vol(D1*3300,2);
				
        TIM_ClearITPendingBit(TIM1, TIM_IT_Update);
    }
}
