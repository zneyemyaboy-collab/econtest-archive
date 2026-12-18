#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "sys.h"
#include "usart.h"
#include "OLED.h"
#include "timer.h"
#include "key.h"
#include "ADC.h"
#include "auxiliary.h"
#include "pid.h"
#include "Kalman.h"

uint8_t Key_val;
uint16_t arr=3600;
uint16_t set_vol,data;
float AD_val[10];
float AD_avg=0;
uint8_t AD_Num=0;
float UPID = 30;  //电压环调压系数
float now_vol;
PID_TypeDef pid_data;
float main_mode=0;
float K=40.51;
float x=0.01;
uint8_t PWM_flag=0;

void Relay_init(void)
{
    //定义一个GPIO_InitTypeDef类型的结构体
	GPIO_InitTypeDef GPIO_InitStructure;
	//开启GPIOC的外设时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA,ENABLE);
	//选择要控制的GPIO引脚
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10 | GPIO_Pin_11 |GPIO_Pin_12;
	//设置引脚模式为推挽输出模式
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
	//设置引脚速率为50MHz
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	//调用库函数，初始化GPIOA
	GPIO_Init(GPIOA,&GPIO_InitStructure);
}

int main(void)
{
  delay_init();
	uart_init(1000000);
	OLED_Init();
	key_init();
	TIME4_Init(7199,0);
	Adc_Init();
	UPID_init(&pid_data); 
	Relay_init();
	pid_data.initial_value=set_vol;
	set_vol=30;
	printf("OKOK\r\n");
	while (1)
	{
		AD_val[AD_Num]=(float)Read_ADC(ADC_Channel_8);
		Key_val=key_scan(0);
		data=Received_data();  
    AD_Num++;		
		if(AD_Num==10)
		{
			AD_avg=median_mean_filter(AD_val,10);
			now_vol=(3.2999*AD_avg/4096-1.65)*K;
			pid_data.current_value=now_vol;
			AD_Num=0;
		}
		UPID=PID_count(&pid_data);
		if(data!=0) 
		{
			set_vol=data;
			pid_data.initial_value=set_vol;
		}
		if(Key_val != 0)
		{
			if(main_mode==0)
			{
				if(Key_val==1) set_vol-=1; 
				if(Key_val==5) set_vol+=1;
			}
			if(main_mode==1)
			{
				if(Key_val==1) pid_data.kp-=x; 
				if(Key_val==5) pid_data.kp+=x;
			}
			if(main_mode==2)
			{
				if(Key_val==1) pid_data.ki-=x; 
				if(Key_val==5) pid_data.ki+=x;
			}
			if(main_mode==3)
			{
				if(Key_val==1) pid_data.kd-=x; 
				if(Key_val==5) pid_data.kd+=x;
			}
			if(main_mode==4)
			{
				if(Key_val==1) K-=x; 
				if(Key_val==5) K+=x;
			}
			if(main_mode==5)
			{
				if(Key_val==1) 
				{
					GPIO_WriteBit(GPIOA, GPIO_Pin_10, 0);
					GPIO_WriteBit(GPIOA, GPIO_Pin_11, 0);
					GPIO_WriteBit(GPIOA, GPIO_Pin_12, 0);
				}					
				if(Key_val==5)
				{
					GPIO_WriteBit(GPIOA, GPIO_Pin_10, 1);
					GPIO_WriteBit(GPIOA, GPIO_Pin_11, 1);
					GPIO_WriteBit(GPIOA, GPIO_Pin_12, 1);
				}
			}
			if(main_mode==6)
			{
				if(Key_val==1) PWM_flag=0; 				
				if(Key_val==5) PWM_flag=1;
			}
			if(Key_val==3) main_mode++;
			if(Key_val==2) x*=10;
			if(Key_val==4) x/=10;
			if(main_mode==7) main_mode=0;
			pid_data.initial_value=set_vol;
		}
		if(PWM_flag==0) arr=6000; 
		if(PWM_flag==1)
		{
			arr-=UPID*100;
			if(arr>=7200) arr=7000;
			if(arr<=0) arr=0;
		}
		TIM_SetCompare1(TIM4,arr);	  //占空比50%
		TIM_SetCompare2(TIM4,arr);	  //占空比50%
		TIM_SetCompare3(TIM4,arr);	  //占空比50%
		TIM_SetCompare4(TIM4,arr);	  //占空比50%
		OLED_Printf(0, 0, OLED_8X16, "now Vol:%.2f   ", now_vol);
		OLED_Printf(0, 16, OLED_8X16, "set Vol:%d  ", set_vol);
		OLED_Printf(0, 32, OLED_8X16, "arr:%d   ", arr);
		OLED_Printf(0, 48, OLED_8X16, "mode:%f", main_mode);
		OLED_Printf(12*8, 16, OLED_8X16, "%.3f", x);
		if(main_mode==0) OLED_Printf(56, 48, OLED_8X16, "a:%.2f   ", AD_avg);
		if(main_mode==1) OLED_Printf(56, 48, OLED_8X16, "Kp:%.2f  ", pid_data.kp);
    if(main_mode==2) OLED_Printf(56, 48, OLED_8X16, "Ki:%.2f  ", pid_data.ki);
    if(main_mode==3) OLED_Printf(56, 48, OLED_8X16, "Kd:%.2f  ", pid_data.kd);
    if(main_mode==4) OLED_Printf(56, 48, OLED_8X16, "K:%.2f   ", K);
    if(main_mode==5) OLED_Printf(56, 48, OLED_8X16, " Re      ");
    if(main_mode==6) OLED_Printf(56, 48, OLED_8X16, "PWM:%d   ",PWM_flag);		
		OLED_Update();
		delay_ms(20);
	}
}
