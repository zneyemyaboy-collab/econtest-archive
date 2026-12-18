#include "stm32f4xx.h"    
#include "arm_math.h"  
#include "usart.h"
#include "delay.h"
#include "oled.h"	
#include "adc.h"
#include "pid.h"
#include "key.h"
#include "spwm.h"
#include "pwm.h"
#include "timer.h"
#include "led.h" 
#include "beep.h" 
#include "dac.h"
#include "PLL.h"
#include "sd.h" 
#include "dma.h"
u8 key;
u8 step = 1;
             
float Target_Current = 200;  //500/1A
float ACDC_Voltage,DCDC_Voltage,DCDC_Current;   //ACDC、DCDC输出电压、DCDC输出电流
float DC_V=36.0,DC_I=1;         //DCDC目标电压、电流值
float PF,PF_Target = 1;      //功率因数,功率因数目标值
float	Pf_Target =100;        //按键初始化
float AC_V=28,AC_I=0;       //ACDC输入电压、电流值

 
void Transmission_UART(void)
{
	u8  Transmission[13], t = 0;                //传输数据

	USART_SendData(USART1, 0XFF);         //向串口1发送数据
	while (USART_GetFlagStatus(USART1, USART_FLAG_TC) != SET);//等待发送结束
	USART_SendData(USART1, 0XFF);         //向串口1发送数据
	while (USART_GetFlagStatus(USART1, USART_FLAG_TC) != SET);//等待发送结束

	Transmission[0] = (int)(DCDC_Voltage * 100) / 100;     //直流输出电压
	Transmission[1] = (int)(DCDC_Voltage * 100) % 100;

	Transmission[2] = (int)(DC_I * 100) / 100;             //电流值
	Transmission[3] = (int)(DC_I * 100) % 100;

	if (PF_Target > 0)  	Transmission[4] = 1;	         //功率因数正负 1正 0负
	else   Transmission[4] = 0;

	Transmission[5] = (int)(PF_Target * 100) / 100;      //功率因素目标值
	Transmission[6] = (int)(PF_Target * 100) % 100;

	if (PF > 0)  	Transmission[7] = 1;	               //实际功率因数正负
	else          Transmission[7] = 0;
	Transmission[8] = (int)(PF * 100) / 100;             //实际功率因数
	Transmission[9] = (int)(PF * 100) % 100;

	Transmission[10] = (int)(PF * 100) / 100;             //实际功率因数
	Transmission[11] = (int)(PF * 100) % 100;

	Transmission[12] = 0X3D;

	for (t = 0; t < 13; t++)
	{
		USART_SendData(USART1, Transmission[t]);         //向串口1发送数据
		while (USART_GetFlagStatus(USART1, USART_FLAG_TC) != SET);//等待发送结束
	}
}
    	 



int main(void)
{
	static u8 i = 0,t;
	float pf1 = 0;    
	delay_init(168);                  //延时初始化
	SineWave_Data(400, SinTab, 1.0);  //生成输出正弦波的波形表  	          
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2); //设置NVIC中断分组2:2位抢占优先级，2位响应优先级
	KEY_Init();                        //KEY IO初始化
	SOGI_Init(&Sin, 1);                //二阶广义积分参数初始化
	SOGI_Init(&Cos, 0);                //二阶广义积分参数初始化
	Second_order_Filter_Init(&AC_DC_V, 500, 20000, 1, BIQUAD_LOWPASS);
	Second_order_Filter_Init(&DC_DC_V, 500, 20000, 1, BIQUAD_LOWPASS);
	Second_order_Filter_Init(&DC_DC_I, 500, 20000, 1, BIQUAD_LOWPASS);
	Adc_Init();                        //ADC采集初始化	
	PID_Init();                        //PID参数初始化
//	LED_Init();                      //LED初始化
	SD_Init();
	DCDC_SD = 0;
	ACDC_SD = 0;	
	BEEP_Init();                       //蜂鸣器初始化
	MYDMA_Config(DMA2_Stream2,DMA_Channel_4,(u32)&USART1->DR,(u32)SendBuff,SEND_BUF_SIZE);//DMA2,STEAM7,CH4,外设为串口1,存储器为SendBuff,长度为:SEND_BUF_SIZE.   
	uart_init(9600);                   //串口初始化 
	TIM1_PWM_Init(4199, 0);            //定时器1初始化
	TIM8_PWM_Init(4199, 0);            //定时器8初始化
	TIM2_NVIC_Init(4199, 19);            //定时器8初始化

	while (1)
	{

		i++;
		if (i == 10)
		{
			Transmission_UART();
			i = 0;
		}


		if (a==1)   //判断是否接收到了数据
		{
			if (SendBuff[0] == 0xFF)
			{
				if (SendBuff[2] == 0x01)    //电压调节
				{
					DC_V = SendBuff[3] - 1 + (float)(SendBuff[4] - 1) / 100;
				}
				else if (SendBuff[2] == 0x02)    //电电流调节
				{
					DC_I = SendBuff[3]-1+ (float)(SendBuff[4]-1)/100;
				}
				else if (SendBuff[2] == 0x03)   //功率因数
				{

					if ((SendBuff[3] - 1) > 0)
						pf1 = (float)(SendBuff[4] - 1) / 100;
					else
						pf1 = 0 - (float)(SendBuff[4] - 1) / 100;
					if(pf1==0.95)       pf1=0.96;
					if(pf1==0.90)       pf1=0.91;
				}
				
			}
			a = 0;
		}

		if ((pf1 >= 0.85 && pf1 <= 1) || (pf1 <= -0.85 && pf1 >= -0.99))   PF_Target = -1 * pf1;

		key = KEY_Scan(0);

		switch (key)
		{
		case 0:     //无按键按下

			break;
		case 1:     //--
			Pf_Target -= step;
			if (Pf_Target <= 85 && Pf_Target >= 70) Pf_Target = 85;
			if (Pf_Target <= -100) 	Pf_Target = 100;
			PF_Target = ((float)-1 * Pf_Target / 100);
			break;
		case 2:     //++
			Pf_Target += step;
			if (Pf_Target > 100)    Pf_Target = -99;
			if (Pf_Target >= -85 && Pf_Target <= -70)   Pf_Target = -85;
			PF_Target = ((float)-1 * Pf_Target / 100);
			break;

		case 3:     //步进
			step += 2;
			if (step == 7) step = 1;
			break;

		case 4:
			ACDC_SD=1;
			OLED_Init();                       //OLED初始化	
			OLED_Clear();                      //清屏函数
			OLED_ShowString(0, 0, "ADC_Val=", 12);
			OLED_ShowString(0, 12, "ADC_I=", 12);
			OLED_ShowString(0, 24, "AC_I=", 12);
			OLED_ShowString(60, 24, "AC_V=", 12);
			OLED_ShowString(0, 36, "DC_V=", 12);
			OLED_ShowString(72, 36, "DC_I=", 12);
			OLED_ShowString(0, 48, "PF_T=", 12);
			OLED_ShowString(66, 48, "PF=", 12);
			break;
		}

		if (i == 1)
		{
			
			OLED_ShowFloat(48, 0, ACDC_Voltage, 2, 2, 12);
			OLED_ShowFloat(96, 0, DCDC_Voltage, 2, 2, 12);
			OLED_ShowFloat(36, 12, DCDC_Current, 1, 2, 12);
			OLED_ShowFloat(30, 24, 0.001746190939564f * AC_I + 0.015613623347536f, 1, 2, 12);
			OLED_ShowFloat(90, 24, AC_V, 2, 2, 12);
			OLED_ShowFloat(30, 36, DC_V, 2, 2, 12);
			OLED_ShowFloat(102, 36, DC_I, 1, 2, 12);
			if (PF_Target > 0)  OLED_ShowChar(30, 48, '-', 12, 1);
			else                OLED_ShowChar(30, 48, '+', 12, 1);
			OLED_ShowFloat(36, 48, fabs(PF_Target)+0.01, 1, 2, 12);
			if (PF > 0)         OLED_ShowChar(84, 48, '+', 12, 1);
			else                OLED_ShowChar(84, 48, '-', 12, 1);
			OLED_ShowFloat(90, 48, fabs(PF), 1, 2, 12);
			OLED_Refresh_Gram();//更新显示
		}
		
	}
}



