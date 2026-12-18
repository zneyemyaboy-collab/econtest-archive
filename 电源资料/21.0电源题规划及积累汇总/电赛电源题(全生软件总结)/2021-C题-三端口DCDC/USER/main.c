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


extern uint32_t spwm_data[SPWM_POINTS];
//extern uint32_t ADC_VOL[3];

uint32_t adc1,adc2,adc3; 

u8 Keynum,mode=0;

//电池稳定30v的环
PID_TypeDef U_PID;

//前级稳定最大功率
PID_TypeDef Uref_PID;

float duty1=0.5,duty2=0.5;

float uref = 3.3f / 4095.0f; 
//输入电压；输入电流；输出电压；
float Vin ,Iin ,Vo=0;
//计算光伏的电压Us=10Ω*Iin+Vin；
float  Us;//




////读取通道电压值
//uint32_t Get_vol()	 //Channel选择采样次数
//{
//	unsigned int sum = 0, temp,pjvol;
//	u8  number;
//	for (number = 0; number < 6; number++)	   	            //每通道采N次		
//	{
//		temp = ADC_VOL[number];
//		sum += temp;			//通道Channel	  	
//	}
//	pjvol = sum / 6;
//	sum = 0;
//	return pjvol;
//}




/*自定义函数区域*/ 
void Master_Slave_PWM_Init(void);
float cac_rms(float x);
int main(void)
{ 
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
	delay_init(168);  //初始化延时函数

	LED_Init();				//初始化LED端口 
	BEEP_Init();      //初始化蜂鸣器端口
	KEY_Init();       //初始化与按键连接的硬件接口	
	OLED_Init();
	uart_init(115200);
	TIM1_PWM_Init(4200-1,1-1);
	TIM8_PWM_Init(4200-1,1-1);
	
	
	TIM6_Configuration();
	ADC123_Init();

//电池buck
UPID_init(&U_PID);
		U_PID.kp=0.01;
		U_PID.ki=0.00001;
		U_PID.kd=0.0;
		U_PID.initial_value=30;
//光伏给负载
UPID_init(&Uref_PID);	
	Uref_PID.kp=0.005;
	Uref_PID.ki=0.00001;
	Uref_PID.kd=0.00;
	



	while(1) 
	{
		
		Keynum=KEY_Scan(0);
		
//				if(Keynum==KEY1_PRES)
//				{				
//						 mode++;
//						 mode%=2;
//				}


			OLED_Printf(78,48,OLED_6X8,"mode:%d",mode);
		
		
			OLED_Printf(0,0,OLED_6X8,"duty1:%.2f  ",duty1);
			OLED_Printf(68,0,OLED_6X8,"duty2:%.2f  ",duty2);
	
			OLED_Printf(0,48,OLED_6X8,"Uo:%.2f  ",Vo);	
			OLED_Printf(0,16,OLED_6X8,"Uin:%.2f  ",Vin);	
			OLED_Printf(0,32,OLED_6X8,"Iin:%.2f  ",Iin);	

			OLED_Update();
			}
		

}



#define POWER_THRESHOLD    32.0f    // 输入功率阈值(W)，低于此值认为功率不足
/*************************************中断函数************************************/
void TIM6_DAC_IRQHandler(void)
{
	static u8 count=0;
	float c;
    if (TIM_GetITStatus(TIM6, TIM_IT_Update) != RESET)
    {
				

			  Vin = (ADC_GetConversionValue(ADC2) * uref - 1.65)*42.3 +0.075*(15-Vin);
        Iin = (ADC_GetConversionValue(ADC1)* uref - 1.65)*6.1184+0.13*(1.6-Iin) ;
        Vo = (ADC_GetConversionValue(ADC3)* uref - 1.65)*40.5-0.0193*(20-Vo);
//连续四个50us采集平均值
			
			
//////////////////////稳定输入的最大功率//////////////////////////////////
					Us=10.1*Iin+Vin;//计算光伏板子的输出电压值											//
					Uref_PID.initial_value = Us/2-0.25;//目标值											//	
					Uref_PID.current_value=Vin;//实际值														//
					duty1+=PID_count(&Uref_PID);//pi进行                          //
			     //限幅  		                                                  //
					if(duty1>0.90) 																								//
					duty1=0.90;																									 	//
					else if(duty1<0.1)                                            //
					duty1=0.1;  																									//
																																				//
					PWM1_Out(duty1);//锁定最大的功率                              //
//////////////////////////////////////////////////////////////////////////

/////////////////////稳定输出的30v//////////////////////////////////////
					U_PID.current_value=Vo;                                       // 
					duty2-=PID_count(&U_PID);//增量                               //
					                                                              // 
					if(duty2>0.90)                                                // 
						duty2=0.90;                                                 // 
					else if(duty2<0.1)                                            // 
					duty2=0.1;  																									//
													
					PWM2_Out(duty2);//反馈输出电压，稳定30v                       //
////////////////////////////////////////////////////////////////////////                                                                        
        
				
				TIM_ClearITPendingBit(TIM6, TIM_IT_Update); // 清除中断标志         
    }		
}



























