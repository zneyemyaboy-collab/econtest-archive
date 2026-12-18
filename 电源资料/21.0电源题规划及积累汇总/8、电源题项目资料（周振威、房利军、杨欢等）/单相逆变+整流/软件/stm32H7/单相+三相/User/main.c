/************************************************
STM32H743 裸机电源开发
          HAL库版本
作者：ZhouA  VERSION 1.0
************************************************/
#include "main.h"

/***********************************中断函数&&核心控制************************************/
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) //hal中断处理函数
{
    if (htim->Instance == TIM2)//整流控制
    {
			  // 测量电流、电压
				Vac=adc_get_result(ADC_CHANNEL_17);
				Iac=adc_get_result(ADC_CHANNEL_14);
				Vo =adc_get_result(ADC_CHANNEL_15);
			
			  // 计算电流电压实际值
				g_acdc_ctrlpar.vac = Vacg = (Vac * uref - 1.65) * 31.2;              //交流电压
				g_acdc_ctrlpar.iac = Iacg = (Iac * uref - 1.65) * K_iac;             //交流电流
				g_acdc_ctrlpar.vbus = Vog = cac_rms((Vo * uref - 1.65) * K_vo);      //母线电压
				
			  // 计算电流电压角度
			  spll_sogi_PF(&spll_data_U, Vacg, PF);	
				g_acdc_ctrlpar.sintheta = Cos_wave_u = cosf(spll_data_U.theta);
				
		    //控制逻辑
				PID = pid_controller(&I_PID,Cos_wave_u*I_set,Iacg);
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
					TIM1->CCR1 = Mid_Value + Mid_Value * PID;
					TIM1->CCR2 = Mid_Value - Mid_Value * PID;
				}
				else if(PWM_flag==1&&I_loop==2)
				{
					TIM1->CCR1 = D1*Mid_Value*2;
					TIM1->CCR2 = D2*Mid_Value*2;
				}
				
				//查看是否锁相完成
				if(I_loop==0) dac_set_voltage(1,(Mid_Value + Cos_wave_u * Mid_Value * 0.8)*3300/10000);//dac PA4		
        else if(I_loop==1) dac_set_voltage(1,(Mid_Value + Mid_Value * PID)*3300/10000);	
        else if(I_loop==2) dac_set_voltage(1,D1*3300);				
		}
		if (htim->Instance == TIM3)//逆变控制
    {
			  // 开环
			  U_alpha = 20;
			  U_beta = 0;
			
			  //计算角度
			  svpwm_Va=adc_get_result(ADC_CHANNEL_11);
				svpwm_Va = (svpwm_Va * uref - 1.65) * 31.2;
				spll_sogi_PF(&PFC, svpwm_Va,pha);	
				svpwm_Theta = PFC.theta; // U_ab 的相位（度）
			
			  //计算占空比
				svpwm();  
			  if(svpwm_flag==1)
				{
					TIM8->CCR1 = *switchtime[0];
					TIM8->CCR2 = *switchtime[1];
					TIM8->CCR3 = *switchtime[2];
				}
				
				//查看调制波
				dac_set_voltage(2,*switchtime[1]*3300/svpwm_arr); //dac PA5
		}
}

/*************************************主函数&&仅调参************************************/
int main(void)
{
    sys_cache_enable();                   // 打开L1-Cache  
    HAL_Init();                           // 初始化HAL库 
    sys_stm32_clock_init(160, 5, 2, 4);   // 设置时钟, 400Mhz 
    delay_init(400);                      // 延时初始化 
	  usart_init(115200);                   // 串口初始化 
	  Init_ALL();                           // 初始化所有外设 
	  Init_data();                          // 初始化所有数据  
    while (1)
    {
			  Key_Control(); //按键控制
				Menu_Show();   //屏幕显示
			  LED1_TOGGLE(); //LED闪烁
        delay_ms(20);
    }
}

/*************************************其他函数************************************/
//外设初始化
void Init_ALL()
{
	  mpu_memory_protection();              // MPU初始化
    led_init();                           // 初始化LED 
	  adc_init();                           // adc初始化
	  dac_init(1);                          // DAC初始化
	  dac_init(2);                          // DAC初始化
	  key_init();                           // 按键初始化 
	  TIM1_SPWM_Init(10000 - 1, 1 - 1);     // 200Mhz的计数频率 20Khz的周期 
	  SVPWM_Init();                         // 200Mhz的计数频率 16Khz的周期
	  INT_TIM2_Config();                    // 整流中断控制初始化
	  INT_TIM3_Config();                    // 逆变中断控制初始化
	  Timer2_Start();                       // 开启spwm中断
	  Timer3_Start();                       // 开启svpwm中断
    CtrlPWM1Outputs(0);                   // 关闭PWM输出
	  svpwm_off();                          // 关闭svpwm输出
	  LCD_Init();                           // 屏幕初始化
	  LCD_Fill(0,0,LCD_W,LCD_H,BLACK);      // 屏幕刷新 
}
//数据初始化
void Init_data()
{
	  sogi_pll_init(&spll_data_U, 50 * value_2pi, 0.00005f); // 锁相环初始化
	  sogi_pll_init(&PFC, 50 * value_2pi, 0.00005f); // 锁相环初始化
	  pid_init(&I_PID, -0.02, 0.01, 0.000001, 0.00005f, -1, 1, -0.5, 0.5);
}
//按键控制
void Key_Control()
{
		Key_val=key_scan(0);
	  if(main_mode==0)
		{
			switch(Key_val)
			{
				case 5:
					L_mode=mode;
					mode++;
					mode%=8;
				break;
				
			  case 2:
					L_mode=mode;
					if(mode==0) mode=7;
					else mode--;
				break;
				
				case 1:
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
				
				case 4:
					if(mode==0) CtrlPWM1Outputs(1);
				  if(mode==1) I_loop+=1;
				  if(mode==2) PF+=set_k; if(PF>=1) PF=1;
				  if(mode==3) I_set+=set_k;
				  if(mode==4) K_iac+=set_k;
				  if(mode==5) K_vo+=set_k;
				  if(mode==6) g_acdc_ctrlpar.vbus_ref+=set_k;
				  
				break;
				
				case 3:
					if(mode==0) CtrlPWM1Outputs(0);
					if(mode==1) I_loop-=1;
				  if(mode==2) PF-=set_k; if(PF<=0) PF=0;
				  if(mode==3) I_set-=set_k;
				  if(mode==4) K_iac-=set_k;
				  if(mode==5) K_vo-=set_k;
				  if(mode==6) g_acdc_ctrlpar.vbus_ref-=set_k;
				break;
			}	
	  }
		if(main_mode==1)
		{
			switch(Key_val)
			{
				case 5:
					L_mode=mode;
					mode++;
					mode%=3;
				break;
				
				case 2:
					L_mode=mode;
					if(mode==0) mode=2;
					else mode--;
				break;
				
				case 1:
					if(mode==2) 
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
				
				case 4:
					if(mode==0) svpwm_on();
				  if(mode==1) pha+=0.001; if(pha>=1) pha=1;
				break;
				
				case 3:
					if(mode==0) svpwm_off();
				  if(mode==1) pha-=0.001; if(pha<=0) pha=0;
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
			LCD_printf(20,line3,LGRAY,BLACK,16,0,"PWM: %d    ",PWM_flag);	
			LCD_printf(20,line4,LGRAY,BLACK,16,0,"I_flag: %d    ",I_loop);
			LCD_printf(20,line5,LGRAY,BLACK,16,0,"PF: %.2f  ",PF);
			LCD_printf(20,line6,LGRAY,BLACK,16,0,"I_set: %.2f  ",I_set);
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
			LCD_printf(20,line4,LGRAY,BLACK,16,0,"pha: %.3f    ",pha);	
			LCD_ShowChinese(20,line5,"整流控制",LGRAY,BLACK,16,0);
		}
}
