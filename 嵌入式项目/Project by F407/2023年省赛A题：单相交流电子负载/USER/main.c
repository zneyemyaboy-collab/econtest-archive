/*******************单相逆变******************/
#include "stm32f4xx.h"                  
#include "delay.h"
#include "usart.h"
#include "spwm.h"
#include "lcd.h"
#include "pid.h"
#include "dac.h"
#include "adc.h"
#include "oled.h"
#include "pwm.h"
#include "key.h"
#include "timer.h"
#include "pfc.h"

/*******************函数定义区****************/
void Init_All(void);
void OLED_ShowMenu(void);

/*******************宏定义区******************/

/*******************变量定义区****************/
float Add_theta=value_2pi/400;
float theta=0;
float32_t cos_vol;
float duty1=0.5,duty2=0.5,duty5=0.5,duty6=0.5,duty3;                           //占空比控制
PID_TypeDef AC_DC,DC_AC;
float Vo_target=15;						
/*ACDC参数*/
float Iacg,Uacg,Uo;  
float Ui_rms,Ii_rms;                          //电压有效值
float Uref = 3.3f / 4095.0f; 
u16 Key_val,Menu=0; //按键参数
u16 ACDC_State=0,DCAC_State=0;
SOGI_PLL_DATA_DEF SOGI_U;
u16 pf_mode=0;
float PF=1;
float acdc_ipwm,i_set;
float Uacg_rms,Iacg_rms,Uo_rms;
const float max=0.8;
PID_TypeDef I_loop;

/*******************主函数区******************/
int main()
{
	Init_All();
	ADC123_Init();
//	duty1_PID_init(&AC_DC);
	IPID_init(&DC_AC);
	while(1)
	{
				Key_val=KEY_Scan(0);
		
		if(Key_val==KEY1_PRES)
		{
			Menu++;
			if(Menu==4)
			{
				Menu=0;
			}
		}
		if(Menu==0)//前级整流模式控制界面
		{
			if(Key_val==KEY2_PRES)
			{
				ACDC_State=1;
				TIM_Cmd(TIM1,ENABLE);
			}
			if(Key_val==KEY5_PRES)
			{
				ACDC_State=0;
				TIM_Cmd(TIM1,DISABLE);
			}			
		}
		if(Menu==1)//选择负载类型模式
		{
			if(Key_val==KEY5_PRES)
			{
				OLED_Printf(70,1,OLED_6X8,"Mode:C");
				pf_mode=1;
			}			
			if(Key_val==KEY2_PRES)
			{
				OLED_Printf(70,1,OLED_6X8,"Mode:L");
				pf_mode=0;
			}
		}
		if(Menu==2)//功率因数步进调节
		{
			if(PF>1.00){PF=1.00;}
			if(PF<0.01){PF=0.01;}
			
			if(Key_val==KEY2_PRES && PF<1.00)
			{
				PF+=0.05;
			}
			if(Key_val==KEY5_PRES && PF>0.40)
			{
				PF-=0.05;
			}
			if(Key_val==KEY4_PRES && PF<1.00)
			{
				PF+=0.1;
			}
			if(Key_val==KEY3_PRES && PF>0.40)
			{
				PF-=0.1;
			}
		}
		if(Menu==3)
		{
			if(Key_val==KEY2_PRES)
			{
				DCAC_State=1;
				TIM_Cmd(TIM8,ENABLE);
			}
			if(Key_val==KEY5_PRES)
			{
				DCAC_State=0;
				TIM_Cmd(TIM8,DISABLE);
			}
		}
		OLED_ShowMenu();
		OLED_Update();
		
	}
}

 
void TIM3_IRQHandler()
{
	if(TIM_GetITStatus(TIM3,TIM_IT_Update)!=RESET)
	{

		
		g_acdc_ctrlpar.vac = Uacg = (ADC_GetConversionValue(ADC2)*Uref-1.65)*49.625;//母线电压
		g_acdc_ctrlpar.iac = Iacg = (ADC_GetConversionValue(ADC1)*Uref-1.65)*5.4801;//母线电流
		g_acdc_ctrlpar.vbus = Uo = (ADC_GetConversionValue(ADC3)*Uref-1.65)*53.1326/21.48*36.64;//输出交流电压
		
		Uacg_rms=cac_rms(Uacg);//母线电压有效值
		Iacg_rms=cac_rms1(Iacg);//母线电流有效值
		Uo_rms=cac_rms2(Uo);
		
		
		DC_AC.current_value=Iacg_rms;//实际值；；目标值是2A
		duty3+=PID_count(&DC_AC);	
	//限幅
		if(duty3>0.9)
			duty3=0.9;
		else if(duty3<0.1)
			duty3=0.1;	

		if(PF<1&&pf_mode==0)
		{
			spll_sogi_PF(&SOGI_U,Uacg,PF-0.013,pf_mode);
		}
		if(PF<1&&pf_mode==1)
		{
			spll_sogi_PF(&SOGI_U,Uacg,PF+0.023,pf_mode);
		}
		if(PF==1)	
		{
			spll_sogi_PF(&SOGI_U,Uacg,PF,pf_mode);
		}


		cos_vol = arm_cos_f32(SOGI_U.theta);//得出电网交流相位   
		
		i_set = pi_func(&vloop_pi,50,Uo_rms);
		acdc_ipwm =( Uacg-(cos_vol*i_set-Iacg)*13.0f)/Uo_rms;

	
		if(acdc_ipwm>0.95)
		{
			acdc_ipwm=0.95;
		}
		if(acdc_ipwm<-0.95)
		{
			acdc_ipwm=-0.95;
		}
		
	if(ACDC_State==1)
	{
        duty1 = 0.5+0.5*acdc_ipwm;
        duty2 = 0.5-0.5*acdc_ipwm;

		PWM1_Out(duty1);
		PWM2_Out(duty2);

	}
			
	if(DCAC_State==1)
	{
        duty5 = 0.5+0.5*cos_vol*duty3;
        duty6 = 0.5-0.5*cos_vol*duty3;

		PWM5_Out(duty5);
		PWM6_Out(duty6);
	}
		DAC_SetChannel2Data(DAC_Align_12b_R,2048+cos_vol*2047);
		TIM_ClearITPendingBit(TIM3,TIM_IT_Update);
	}
}
 
  void Init_All()
{
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
	delay_init(168);
	LCD_Init();
	uart_init(115200);
	OLED_Init();
	KEY_Init();
	Dac_Init();
	TIM1_SPWM_Init(8400-1,1-1);//定时器1初始化
//	TIM1_PWM_Init(8400-1,1-1);
	TIM8_PWM_Init(8400-1,1-1);
	TIM3_Int_Init(4200-1,1-1);//中断定时器3初始化
	sogi_pll_init(&SOGI_U,50*value_2pi,0.00005f);
}

void OLED_ShowMenu(void)
{
	OLED_Printf(1,1,OLED_6X8,"Menu:%d",Menu);
	OLED_Printf(70,1,OLED_6X8,"Mode:");
	OLED_Printf(1,10,OLED_6X8,"AC-DC:%d",ACDC_State);
	OLED_Printf(70,10,OLED_6X8,"DC-AC:%d",DCAC_State);
	OLED_Printf(1,19,OLED_6X8,"Urms:%.2f",Uacg_rms);
	OLED_Printf(1,28,OLED_6X8,"Irms:%.2f",Iacg_rms);
	OLED_Printf(1,37,OLED_6X8,"Uo_rms:%.2f",Uo_rms);
	OLED_Printf(1,46,OLED_6X8,"PF:%.2f",PF);
	OLED_Printf(1,55,OLED_6X8,"duy1:%.2f",duty1);
	OLED_Printf(60,55,OLED_6X8,"duy2:%.2f",duty2);
	OLED_Printf(50,46,OLED_6X8,"i_set:%.2f",i_set);

}



