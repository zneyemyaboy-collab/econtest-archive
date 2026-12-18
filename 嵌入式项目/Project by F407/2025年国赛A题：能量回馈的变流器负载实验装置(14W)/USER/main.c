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
//float32_t kua=10.09;/13.20*8.36
//float32_t kub=11.61;/13.11*8.43
//float32_t kuc=10.21;/13.42*8.29

float32_t kua=26.7828;
float32_t kub=26.8886;
float32_t kuc=26.0602;
float32_t kio=5.45;

//float32_t kdc=38.60186669380;

u8 Keynum,mode=0,flag_ok=0,PWM_mode=0,DCDC_Flag=0,I_loop=0,UPID_Flag=0;;
float32_t uref = 3.3f / 4095.0f; 

/*自发变量*/
float32_t angle=400;
float32_t Add_theta=value_2pi/400;   //角度增量/100->200hz    /200->100hz     /400->50hz     /800->25hz     1600->12.5hz
float32_t theta=0;                   //角度
float32_t Udc=60;                    //输入电压

/*dq算法三相逆变*/
float32_t Ua,Ub,Uc,Ia,Ib,Ic;         //三相电压电流
float32_t Uag,Ubg,Ucg,Iag,Ibg,Icg;   //三相电压电流有效值
float32_t Ud=23.90,Uq=0;                //三相电压dq轴
float32_t Ud_out=23.9,Uq_out=0;        //三相电压dq轴目标值
float32_t Vd=0,Vq=0;                 //PID输出

/* 步进值变量*/
float32_t current_freq;
float32_t target_freq;
float32_t delta_angle = 0;

float32_t Uab,Ubc,Uca;

float32_t Ico;						 //直流输出电压
float32_t duty=0.8,duty1=0.5;

PID_TypeDef Uq_pid,Ud_pid;       //电压环
PID_TypeDef Ico_pid;			 //电流环

SVPWM_T svpwm_t;//svpwm调制

void UPID_init2(PID_TypeDef *p)
{
	p->kp =0.22;//0.22//0.73
	p->ki = 0.0001;//0.0245
	p->kd = 0.000;
	p->initial_value = 32;
	p->L_different = 0;
	p->LL_different = 0;
}

void Init_All(void)
{
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
	delay_init(168);  						//初始化延时函数
	uart_init(115200);	
	LED_Init();								//初始化LED端口 
	KEY_Init();      						//初始化与按键连接的硬件接口	
	OLED_Init();		
	Dac_Init();
	TIM6_Configuration();	
	TIM1_PWM_Init(8400-1,1-1);
	TIM8_PWM_Init(8400-1,1-1);	
	Adc_Init();
	UPID_init(&Ud_pid);						//d环pid初始化
	UPID_init(&Uq_pid);						//q环pid初始化
	IPID_init(&Ico_pid);					//电流环pid初始化
}

int main(void)
{ 
	Init_All();
	while(1)
	{
		//按键控制
		Keynum = KEY_Scan(1);
		if(Keynum == KEY1_PRES)
		{
			mode++;
			mode%=11;		
		}
		else if(Keynum == KEY4_PRES)
		{
			TIM_CtrlPWMOutputs(TIM1, ENABLE);
			flag_ok=1;
		}
		else if(Keynum == KEY3_PRES)
		{
			TIM_CtrlPWMOutputs(TIM1, DISABLE);
			flag_ok=0;	
		}
		switch(mode)
		{
			case 0:  // 调节PWM模式
				if(Keynum == KEY2_PRES) 
					PWM_mode += 1;
				else if(Keynum == KEY5_PRES) 
					PWM_mode -= 1;
				break;

			case 1:  // 调节d轴目标电压Ud_out
				if(Keynum == KEY2_PRES) 
					Ud_out += 0.1;
				else if(Keynum == KEY5_PRES) 
					Ud_out -= 0.1;
				break;

			case 2:  // 调节q轴目标电压Uq_out
				if(Keynum == KEY2_PRES) 
					Uq_out += 1;
				else if(Keynum == KEY5_PRES) 
					Uq_out -= 1;
				break;

			case 3:  // 调节A相电压系数kua
				if(Keynum == KEY2_PRES) 
					Ud_pid.kp+=0.1;
				else if(Keynum == KEY5_PRES) 
					Ud_pid.kp-=0.1;
				break;

			case 4:  // 调节B相电压系数kub
				if(Keynum == KEY2_PRES) 
					kub += 1;
				else if(Keynum == KEY5_PRES) 
					kub -= 0.1;
				break;

			case 5:  // 调节C相电压系数kuc
				if(Keynum == KEY2_PRES) 
					kuc += 1;
				else if(Keynum == KEY5_PRES) 
					kuc -= 0.1;
				break;

			case 6:  // 调节输出频率（通过angle）
				current_freq = (angle != 0) ? (20000.0f / angle) : 0.0f;  // 计算当前频率
				delta_angle = 0;

				if(Keynum == KEY2_PRES)  // 增加频率
				{
					target_freq = current_freq + 1.0f;
					if(target_freq > 200.0f) 
						target_freq = 200.0f;  // 上限200Hz
					delta_angle = 20000.0f / target_freq - angle;  // 计算angle变化量
				}
				else if(Keynum == KEY5_PRES)  // 减少频率
				{
					target_freq = current_freq - 1.0f;
					if(target_freq < 20.0f) 
						target_freq = 20.0f;  // 下限20Hz
					delta_angle = 20000.0f / target_freq - angle;  // 计算angle变化量
				}

				// 更新angle并限制范围
				angle += delta_angle;
				if(angle < 100) 
					angle = 100;
				if(angle > 1600) 
					angle = 1600;
				break;
				
			case 7:	//DCDC输出
				if(Keynum == KEY2_PRES)
				{
					TIM_CtrlPWMOutputs(TIM8, ENABLE);
					DCDC_Flag=1;
				}
				else if(Keynum == KEY5_PRES)
				{
					TIM_CtrlPWMOutputs(TIM8, DISABLE);
					DCDC_Flag=0;
				}
				break;
			case 8:
				if(Keynum == KEY2_PRES)
				{
					I_loop=1;
				}
				else if(Keynum == KEY5_PRES)
				{
					I_loop=0;
				}
			case 9:
				if(Keynum == KEY2_PRES)
				{
					duty+=0.01;
				}
				else if(Keynum == KEY5_PRES)
				{
					duty-=0.01;
				}
			case 10:
				if(Keynum == KEY2_PRES)
				{
					UPID_Flag=1;
					Ud_pid.kp=0.08;
				}
				else if(Keynum == KEY5_PRES)
				{
					UPID_Flag=0;
					Ud_pid.kp=0.73;
				}
		}

/*屏幕显示*/
		OLED_Printf(OLED_Column_1,OLED_Line_1,OLED_6X8,"Ico:%.2f  ",Ico);
		OLED_Printf(OLED_Column_1,OLED_Line_2,OLED_6X8,"duty:%.2f  ",duty);
		OLED_Printf(OLED_Column_1,OLED_Line_3,OLED_6X8,"freq:%.1f  ",20000/angle);					
		OLED_Printf(OLED_Column_1,OLED_Line_4,OLED_6X8,"Udc:%.2f  ",Udc);	
		OLED_Printf(OLED_Column_1,OLED_Line_5,OLED_6X8,"Ud:%.2f  ",Ud);
		OLED_Printf(OLED_Column_1,OLED_Line_6,OLED_6X8,"Uq:%.2f  ",Uq);
		OLED_Printf(OLED_Column_1,OLED_Line_7,OLED_6X8,"Udo:%.2f  ",Ud_out);
		OLED_Printf(OLED_Column_1,OLED_Line_8,OLED_6X8,"Uqo:%.2f  ",Uq_out);
		
		OLED_Printf(OLED_Column_2,OLED_Line_1,OLED_6X8,"mode:%d   ",mode);
		OLED_Printf(OLED_Column_2,OLED_Line_2,OLED_6X8,"PWM:%d   ",flag_ok);
		OLED_Printf(OLED_Column_2,OLED_Line_3,OLED_6X8,"PWM_mode:%d   ",PWM_mode);
		OLED_Printf(OLED_Column_2,OLED_Line_4,OLED_6X8,"DCDC:%d   ",DCDC_Flag);
		OLED_Printf(OLED_Column_2,OLED_Line_5,OLED_6X8,"I_loop:%d  ",I_loop);	
		OLED_Printf(OLED_Column_2,OLED_Line_6,OLED_6X8,"Kp:%.2f    ",Ud_pid.kp);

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
		Add_theta=value_2pi/angle;

		//获取三相电数据
		Uab = (ADC_VOL[0]* uref - 1.65)* kua;	
		Ubc = (ADC_VOL[1]* uref - 1.65)* kub;	
		Uca = (ADC_VOL[2]* uref - 1.65)* kuc;	
		Ico = (ADC_VOL[3]* uref - 1.65)* kio;	

		Ua = (Uab - Uca) / 1.7320508f; 			//bc线电压
		Ub = (Ubc - Uab) / 1.7320508f; 			//ac线电压
		Uc = (Uca - Ubc) / 1.7320508f; 			//ab线电压
		Ico = cac_rms_Ia(Ico); 					//线电流

		//坐标变化
		transform(Ua,Ub,Uc,theta,&Ud,&Uq);

		//PID控制
		Ud_pid.initial_value=Ud_out;
		Ud_pid.current_value=Ud;

		Uq_pid.initial_value=Uq_out;
		Uq_pid.current_value=Uq;

		Ico_pid.initial_value=2.0+0.03;
		Ico_pid.current_value=Ico;
		
			if(duty1>0.85) {duty1=0.85;}		//电流调制占空比限幅
			else if(duty1<0.45) {duty1=0.45;}

		Vd += PID_count(&Ud_pid);
		Vq += PID_count(&Uq_pid);
		duty1 -=PID_count(&Ico_pid);

		if(Vd>Udc) Vd=Udc;
		else if(Vd<-Udc) Vd=-Udc;
		if(Vq>Udc) Vq=Udc;
		else if(Vq<-Udc) Vq=-Udc;

		//开环模式
		if(PWM_mode==0) svpwm(32,0,theta,Udc,&svpwm_t);

		//闭环
		else if(PWM_mode==1) svpwm(Vd,Vq,theta,Udc,&svpwm_t);

		//PWM调制
		if(flag_ok==1)
		{
			TIM1->CCR1 = svpwm_t.ta*8399;	
			TIM1->CCR2 = svpwm_t.tb*8399;		
			TIM1->CCR3 = svpwm_t.tc*8399;
		}
		if(DCDC_Flag==1)
		{
			PWM6_Out(duty);						//电流开环
		}
		if(I_loop==1)
		{
			duty=duty1;							//电流闭环
		}

		TIM_ClearITPendingBit(TIM6, TIM_IT_Update); // 清除中断标志
    }
}

			