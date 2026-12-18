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
#include "lcd.h"

/************************************变量定义***********************************/
SOGI_PLL_DATA_DEF spll_data;

float32_t uref= 3.3f / 4095.0f;
const float max=0.8;

uint16_t Vac,Iac,Vo;  
float32_t Vacg,Iacg,Vog;

float32_t Cos_wave_u = 0;              //余弦波形的值

u16 Mid_Value = 4200;              //计数器中间值  8400/2 

float D1;
float D2;

float K_iac = 2.4778*2;
float K_vo = 40.41;

uint8_t I_loop=0;
uint8_t mode=0;
uint8_t L_mode=7;
uint8_t Key_val=0;
float set_k=0.01;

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
    //OLED_Init();	                      //初始化OLED屏幕
	  TIM1_SPWM_Init(8399,0);
	  TIM3_Int_Init(4199,0);
	  Dac_Init();                           //初始化DAC
    ADC123_Init();                        //初始化ADC  
	  LCD_Init();                           // 屏幕初始化
	  LCD_Fill(0,0,LCD_W,LCD_H,WHITE);      // 屏幕刷新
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
	  if(Key_val==1) 
		{
			L_mode=mode;
			if(mode==0) mode=6;
			else mode--;
		}
		if(Key_val==2) 
		{
			L_mode=mode;
			mode++;
			mode%=7;
		}		
		if(mode==0)
		{
			if(Key_val==3) CtrlPWM1Outputs(1);
			if(Key_val==4) CtrlPWM1Outputs(0);
		}
		if(mode==1)
		{
			if(Key_val==3) I_loop+=1;
			if(Key_val==4) I_loop-=1;
		}
		if(mode==2)
		{
			if(Key_val==3) 
			{
				PF+=set_k;
				if(PF>=1) PF=1; 
			}
			if(Key_val==4) 
			{
				PF-=set_k;
				if(PF>=1) PF=0;						
			}						
		}
		if(mode==3)
		{
			if(Key_val==3) PFC_mode=1;
			if(Key_val==4) PFC_mode=0;  					
		}
		if(mode==4)
		{
			if(Key_val==3) K_iac+=set_k;
			if(Key_val==4) K_iac-=set_k;  					
		}
		if(mode==5)
		{
			if(Key_val==3) K_vo+=set_k;
			if(Key_val==4) K_vo-=set_k;  					
		}
		if(mode==6)
		{
			if(Key_val==3) g_acdc_ctrlpar.vbus_ref+=set_k;
			if(Key_val==4) g_acdc_ctrlpar.vbus_ref-=set_k;  					
		}
		if(Key_val==5)
		{
			 set_k*=10;
			 if(set_k>10) set_k=0.01;
		}
}
//屏幕显示
void Menu_Show(void)
{
	  LCD_printf(6,16*(L_mode+2),BLACK,WHITE,16,0," ");
	  LCD_printf(6,16*(mode+2),BLACK,WHITE,16,0,">");
	  LCD_ShowChinese(0,line1,"    整流控制  ",BLACK,WHITE,16,0);
	  LCD_printf(20,line2,BLACK,WHITE,16,0,"set_k: %.2f    ",set_k);
		LCD_printf(20,line3,BLACK,WHITE,16,0,"PWM: %d    ",PWM_flag);	
		LCD_printf(20,line4,BLACK,WHITE,16,0,"I_flag: %d    ",I_loop);
		LCD_printf(20,line5,BLACK,WHITE,16,0,"PF: %.2f  ",PF);
		LCD_printf(20,line6,BLACK,WHITE,16,0,"PFC_mode: %d  ",PFC_mode);
		LCD_printf(20,line7,BLACK,WHITE,16,0,"K_iac: %.2f  ",K_iac);
		LCD_printf(20,line8,BLACK,WHITE,16,0,"K_vo: %.2f  ",K_vo);
		LCD_printf(20,line9,BLACK,WHITE,16,0,"Vo: %d  ",Vacg);
}

/************************************中断函数***********************************/
void TIM3_IRQHandler(void)
{
    if (TIM_GetITStatus(TIM3, TIM_IT_Update) == SET) // 溢出中断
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
				
				//双极性调制
			  if(PWM_flag==1&&I_loop==0)
				{
						TIM1->CCR1 = Mid_Value + Cos_wave_u * Mid_Value * 0.8;
						TIM1->CCR2 = Mid_Value - Cos_wave_u * Mid_Value * 0.8;
				}
				else if(PWM_flag==1&&I_loop==1)
				{
						TIM1->CCR1 = D1*Mid_Value*2;
						TIM1->CCR2 = D2*Mid_Value*2;
				}
				
				if(I_loop==0)
				{
					  Dac_Set_Vol((Mid_Value + Cos_wave_u * Mid_Value * 0.8)/8400*3300,1);
				    Dac_Set_Vol((Mid_Value + Cos_wave_u * Mid_Value * 0.8)/8400*3300,2);
				}
				else if(I_loop==1)
				{
					  Dac_Set_Vol((D1*Mid_Value*2)/8400*3300,1);
				    Dac_Set_Vol((D1*Mid_Value*2)/8400*3300,2);
				}
    }
    TIM_ClearITPendingBit(TIM3, TIM_IT_Update); // 清除中断标志位
}
