/*系统头文件*/
#include "sys.h"
#include "delay.h"
#include "usart.h"
/*外设头文件*/
#include "led.h"
#include "pwm.h"
#include "OLED.h"
#include "key.h"
#include "adc.h"
#include "dac.h"
#include "timer.h"
/*算法头文件*/
#include "arm_math.h"
#include "pid.h"
#include "pfc.h"
#include "svpwm.h"

/*参数变量*/
extern uint32_t ADC_VOL[7];   //adc采样
float32_t kua=40.52945;
float32_t kub=40.29487;
float32_t kuc=41.00246;
//float32_t kdc=38.60186669380;

u8 Keynum,mode=0,flag_ok=0,PWM_mode=0;
float32_t uref = 3.3f / 4095.0f; 

/*自发变量*/
float32_t Add_theta=value_2pi/400;   //角度增量
float32_t theta=0;                   //角度
float32_t Udc=36;                    //输入电压

/*dq算法三相逆变*/
float32_t Ua,Ub,Uc,Ia,Ib,Ic;         //三相电压电流
float32_t Uag,Ubg,Ucg,Iag,Ibg,Icg;   //三相电压电流有效值
float32_t Ud=10,Uq=0;                //三相电压dq轴
float32_t Ud_out=10,Uq_out=0;        //三相电压dq轴目标值
float32_t Vd=0,Vq=0;                 //PID输出

PID_TypeDef Uq_pid,Ud_pid;       //电压环
SVPWM_T svpwm_t;//svpwm调制

/*单相整流*/
SOGI_PLL_DATA_DEF SOGI_U;//锁相环

int main(void)
{ 
	//外设初始化
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
	delay_init(168);  //初始化延时函数
	uart_init(115200);	
	LED_Init();				//初始化LED端口 
	KEY_Init();       //初始化与按键连接的硬件接口	
	OLED_Init();		
	Dac_Init();
	TIM6_Configuration();	
	TIM1_PWM_Init(8400-1,1-1);//向上对齐
	TIM8_PWM_Init(8400-1,1-1);//向上对齐	
	Adc_Init();
	LED0;
	//pid初始化
	UPID_init(&Ud_pid);
  UPID_init(&Uq_pid);
	while(1)
	{
		//按键控制
		Keynum = KEY_Scan(0);
		if(Keynum == KEY1_PRES)
		{
			mode++;
			mode%=6;		
		}
		else if(Keynum == KEY4_PRES)
		{
			TIM_CtrlPWMOutputs(TIM1, ENABLE);
			flag_ok=1;
			LED0;	
		}
		else if(Keynum == KEY3_PRES)
		{
			TIM_CtrlPWMOutputs(TIM1, DISABLE);
			flag_ok=0;	
      LED1;	
		}
		if(mode==0)
		{
				if(Keynum == KEY2_PRES) PWM_mode+=1;
				else if(Keynum == KEY5_PRES) PWM_mode-=1;
		}
		else if(mode==1)
		{
				if(Keynum == KEY2_PRES) Ud_out+=1;
				else if(Keynum == KEY5_PRES) Ud_out-=1;
		}
		else if(mode==2)
		{
				if(Keynum == KEY2_PRES) Uq_out+=1;
				else if(Keynum == KEY5_PRES) Uq_out-=1;
		}
		else if(mode==3)
		{
				if(Keynum == KEY2_PRES) kua+=0.1;
				else if(Keynum == KEY5_PRES) kua-=1;
		}
		else if(mode==4)
		{
				if(Keynum == KEY2_PRES) kub+=0.1;
				else if(Keynum == KEY5_PRES) kub-=1;
		}
		else if(mode==5)
		{
				if(Keynum == KEY2_PRES) kuc+=0.1;
				else if(Keynum == KEY5_PRES) kuc-=1;
		}
		//屏幕显示
		OLED_Printf(0,0,OLED_6X8,"Ua:%.2f  ",Uag);
		OLED_Printf(0,8,OLED_6X8,"Ub:%.2f  ",Ubg);
		OLED_Printf(0,16,OLED_6X8,"Uc:%.2f  ",Ucg);	
		OLED_Printf(0,24,OLED_6X8,"Udc:%.2f  ",Udc);
		OLED_Printf(0,32,OLED_6X8,"Ud:%.2f  ",Ud);
		OLED_Printf(0,40,OLED_6X8,"Uq:%.2f  ",Uq);
		OLED_Printf(0,48,OLED_6X8,"Udo:%.2f  ",Ud_out);
		OLED_Printf(0,56,OLED_6X8,"Uqo:%.2f  ",Uq_out);
		OLED_Printf(64,0,OLED_6X8,"kua:%.2f  ",kua);			
		OLED_Printf(64,8,OLED_6X8,"kub:%.2f   ",kub);
		OLED_Printf(64,16,OLED_6X8,"kuc:%.2f   ",kuc);
		//OLED_Printf(64,24,OLED_6X8,"kudc:%.2f   ",kdc);
		OLED_Printf(64,24,OLED_6X8,"Vd:%.2f   ",Vd);
		OLED_Printf(64,32,OLED_6X8,"Vq:%.2f   ",Vq);
		OLED_Printf(64,40,OLED_6X8,"PWM_mode:%d   ",PWM_mode);
		OLED_Printf(64,48,OLED_6X8,"mode:%d   ",mode);
		OLED_Printf(64,56,OLED_6X8,"PWM:%d   ",flag_ok);
	  OLED_Update();
	}
}


/*************************************中断函数************************************/
void TIM6_DAC_IRQHandler(void)
{
		static u8 count=0;
		float32_t c;
		 
		static	uint16_t j=0;
    if (TIM_GetITStatus(TIM6, TIM_IT_Update) != RESET)
    {
			  //角度自增
				theta+=Add_theta;
			  if(theta>=value_2pi) theta=0; 
			  
			  //获取三相电数据
			  Ua = (ADC_VOL[0]* uref - 1.65)* kua;//a电压
			  Ub = (ADC_VOL[1]* uref - 1.65)* kub;//b电压
			  Uc = (ADC_VOL[2]* uref - 1.65)* kuc;//b电压
//				Udc = cac_rms_Udc((ADC_VOL[3]* uref - 1.65)* kdc);//母线电压
        
				Uag = cac_rms_Ua(Ua);
				Ubg = cac_rms_Ub(Ub);
        Ucg = cac_rms_Uc(Uc);
			
			  //坐标变化
			  transform(Ua,Ub,Uc,theta,&Ud,&Uq);
			
			  //PID控制
			  Ud_pid.initial_value=Ud_out;
				Ud_pid.current_value=Ud;

				Uq_pid.initial_value=Uq_out;
				Uq_pid.current_value=Uq;

				Vd += PID_count(&Ud_pid);
				Vq += PID_count(&Uq_pid);

				if(Vd>Udc) Vd=Udc;
				else if(Vd<-Udc) Vd=-Udc;
				if(Vq>Udc) Vq=Udc;
				else if(Vq<-Udc) Vq=-Udc;

			  //开环模式
			  if(PWM_mode==0) svpwm(10,0,theta,Udc,&svpwm_t);
				
				//闭环
				else if(PWM_mode==1) svpwm(Vd,Vq,theta,Udc,&svpwm_t);
				
				//PWM调制
        if(flag_ok==1)
				{
					TIM1->CCR1 = svpwm_t.ta*8399;	
					TIM1->CCR2 = svpwm_t.tb*8399;		
					TIM1->CCR3 = svpwm_t.tc*8399;
				}
				
				DAC_SetChannel1Data(DAC_Align_12b_R,svpwm_t.ta*4095);			
				DAC_SetChannel2Data(DAC_Align_12b_R,svpwm_t.tb*4095);
        TIM_ClearITPendingBit(TIM6, TIM_IT_Update); // 清除中断标志
    }
}

			