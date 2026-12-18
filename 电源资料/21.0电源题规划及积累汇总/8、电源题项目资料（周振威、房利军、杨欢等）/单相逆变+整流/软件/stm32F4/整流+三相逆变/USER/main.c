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
#include "svpwm.h"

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
uint8_t main_mode=0;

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
		printf("系统运行中...\n");
        Key_Control();
			  Menu_Show();
			  delay_ms(20);
	  }
}
/*************************************其他函数************************************/
//外设初始化
void Init_ALL()
{
	uart_init(115200);
    KEY_Init();                           //初始化按键
    //OLED_Init();	                      //初始化OLED屏幕
	  TIM1_SPWM_Init(8399,0);               //整流定时器
	  SVPWM_Init();                         //逆变定时器
	  TIM3_Int_Init(4199,0);                //定时器中断
	  Dac_Init();                           //初始化DAC
    ADC123_Init();                        //初始化ADC  
	  LCD_Init();                           // 屏幕初始化
	  LCD_Fill(0,0,LCD_W,LCD_H,BLACK);      // 屏幕刷新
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
	  if(main_mode==0)
		{
			switch(Key_val)
			{
				case 1:
					L_mode=mode;
				printf("检测到按键 1 按下，mode=%d\n",mode);
					mode++;
					mode%=8;
				break;
				
			  case 2:
					L_mode=mode;
				printf("检测到按键 1 按下，mode=%d\n",mode);
					if(mode==0) mode=7;
					else mode--;
				break;
				
				case 3:
					printf("检测到按键 3 按下，mode=%d\n",mode);
					if(mode==0) CtrlPWM1Outputs(1);
				  if(mode==1) I_loop+=1;
				  if(mode==2) PF+=set_k; if(PF>=1) PF=1;
				  if(mode==3) PFC_mode=1;
				  if(mode==4) K_iac+=set_k;
				  if(mode==5) K_vo+=set_k;
				  if(mode==6) g_acdc_ctrlpar.vbus_ref+=set_k;
				  
				break;
				
				case 4:
					printf("检测到按键 4 按下，mode=%d\n",mode);
					if(mode==0) CtrlPWM1Outputs(0);
					if(mode==1) I_loop-=1;
				  if(mode==2) PF-=set_k; if(PF<=0) PF=0;
				  if(mode==3) PFC_mode=0;
				  if(mode==4) K_iac-=set_k;
				  if(mode==5) K_vo-=set_k;
				  if(mode==6) g_acdc_ctrlpar.vbus_ref-=set_k;
				break;
				
				case 5:
					printf("检测到按键 5 按下，mode=%d\n",mode);
					if(mode==7) 
					{
						main_mode=1;
						LCD_Fill(0,0,LCD_W,LCD_H,BLACK);      // 屏幕刷新		
            mode=0;
            L_mode=2;						
					}
					else
					{
						set_k*=10;
						if(set_k>10) set_k=0.01;
					}
				break;
			}	
	  }
		if(main_mode==1)
		{
			switch(Key_val)
			{
				case 1:
					printf("检测到按键 1 按下，mode=%d\n",mode);
					L_mode=mode;
					mode++;
					mode%=2;
				break;
				
				case 2:
					printf("检测到按键 2 按下，mode=%d\n",mode);
					L_mode=mode;
					if(mode==0) mode=1;
					else mode--;
				break;
				
				case 3:
					printf("检测到按键 3 按下，mode=%d\n",mode);
					if(mode==0) svpwm_on();
				break;
				
				case 4:
					printf("检测到按键 4 按下，mode=%d\n",mode);
					if(mode==0) svpwm_off();
				break;
				
				case 5:
					printf("检测到按键 5 按下，mode=%d\n",mode);
					if(mode==1) 
					{
						main_mode=0;
						LCD_Fill(0,0,LCD_W,LCD_H,BLACK);      // 屏幕刷新		
            mode=0;
            L_mode=2;						
					}
					else
					{
						set_k*=10;
						if(set_k>10) set_k=0.01;
					}
				break;
			 }
	  }
}
//屏幕显示
void Menu_Show(void)
{
	  if(main_mode==0)
		{
			LCD_printf(6,16*(L_mode+2),LGRAY,BLACK,16,0," ");
			LCD_printf(6,16*(mode+2),LGRAY,BLACK,16,0,">");
			LCD_ShowChinese(0,line1,"    整流控制  ",LGRAY,BLACK,16,0);
			LCD_printf(20,line2,LGRAY,BLACK,16,0,"set_k: %.2f    ",set_k);
			LCD_printf(20,line3,LGRAY,BLACK,16,0,"PWM: %d    ",PWM_flag1);	
			LCD_printf(20,line4,LGRAY,BLACK,16,0,"I_flag: %d    ",I_loop);
			LCD_printf(20,line5,LGRAY,BLACK,16,0,"PF: %.2f  ",PF);
			LCD_printf(20,line6,LGRAY,BLACK,16,0,"PFC_mode:%d",PFC_mode);
			LCD_printf(20,line7,LGRAY,BLACK,16,0,"K_iac: %.2f  ",K_iac);
			LCD_printf(20,line8,LGRAY,BLACK,16,0,"K_vo: %.2f  ",K_vo);
			LCD_printf(20,line9,LGRAY,BLACK,16,0,"Vo: %.2f  ",g_acdc_ctrlpar.vbus_ref);
			LCD_ShowChinese(20,line10,"逆变控制",LGRAY,BLACK,16,0);
		}
		if(main_mode==1)
		{
			LCD_printf(6,16*(L_mode+2),LGRAY,BLACK,16,0," ");
			LCD_printf(6,16*(mode+2),LGRAY,BLACK,16,0,">");
			LCD_ShowChinese(0,line1,"    逆变控制  ",LGRAY,BLACK,16,0);
			LCD_printf(20,line2,LGRAY,BLACK,16,0,"set_k: %.2f    ",set_k);
			LCD_printf(20,line3,LGRAY,BLACK,16,0,"SVPWM: %d    ",svpwm_flag);							
			LCD_ShowChinese(20,line4,"整流控制",LGRAY,BLACK,16,0);
		}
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
				//整流
			  if(PWM_flag1==1&&I_loop==0)
				{
						TIM1->CCR1 = Mid_Value + Cos_wave_u * Mid_Value * 0.8;
						TIM1->CCR2 = Mid_Value - Cos_wave_u * Mid_Value * 0.8;
				}
				else if(PWM_flag1==1&&I_loop==1)
				{
						TIM1->CCR1 = D1*Mid_Value*2;
						TIM1->CCR2 = D2*Mid_Value*2;
				}
				
				// 开环
			  U_alpha = 20;
			  U_beta = 0;
			
			  //计算角度
				svpwm_Theta = spll_data.theta + PI; // U_ab 的相位（度）
				if(svpwm_Theta>2*PI) svpwm_Theta-=2*PI;
				
			  //计算占空比
				svpwm();  
				
			  if(svpwm_flag==1)
				{
					TIM8->CCR1 = *switchtime[0];
					TIM8->CCR2 = *switchtime[1];
					TIM8->CCR3 = *switchtime[2];
				}
				
				//查看是否锁相完成
				// 整流
				if(I_loop==0) Dac_Set_Vol((Mid_Value + Cos_wave_u * Mid_Value * 0.8)*3300/10000,1);//dac PA4		
        else if(I_loop==1) Dac_Set_Vol(D1*3300,1);		
				
				Dac_Set_Vol(*switchtime[0]*3300/svpwm_arr,2); //dac PA5
    }
    TIM_ClearITPendingBit(TIM3, TIM_IT_Update); // 清除中断标志位
}
