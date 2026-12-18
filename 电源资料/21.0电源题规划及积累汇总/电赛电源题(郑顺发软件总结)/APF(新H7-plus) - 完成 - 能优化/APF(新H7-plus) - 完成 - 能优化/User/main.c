/************************************************
STM32H743 裸机开发
          HAL库版本
作者：ZhouA  VERSION 1.0
************************************************/
/*************************************头文件************************************/
//系统头文件
#include "sys.h"
#include "usart.h"
#include "delay.h"
//算法头文件
#include "pfc.h"
#include "pid.h"
#include "math.h"
//外设头文件
#include "MPU.h"
#include "led.h"
#include "key.h"
#include "DAC.h"
#include "ADC.h"
#include "spwm.h"
#include "lcd.h"
#include "IIR.h"
#include "repete.h"
/************************************变量定义***********************************/
SOGI_PLL_DATA_DEF spll_data_U,dq;         //锁相环数据

uint16_t Vo = 0,Vi = 0,Ii=0,Io=0;                     //交流电压的基波分量 
float D1,D2;                       //占空比控制
const float max=0.8;
float uref = 3.3f / 65536.0f;        //每个单位的数字值对应的电压值
u16 Mid_Value = 2500;                //计数器中间值  5000/2 
PID_TypeDef U_PID,I_PID;
float Cos_wave_u = 0,Sin_wave_u=0;                  //余弦波形的值
float rc_output,out;
uint8_t Key_val=0;
IIRFilter lowpass_p,lowpass_q,repete;
PID_TypeDef I_PID;
uint8_t flag=0;
float PID_I,PWM;
float h=0.01,h1=0;
float Iq=0,Ip=0,Ip_1=0,Iq_1=0,Ip_2=0,Iq_2=0,Ih=0,Ih_real=0;
float I_set=2,I_set1,I_all=4;
float U_set=25,U_set1;
uint8_t mode=0;


uint8_t U_flag=0;

float Add_theta=2*PI/400;
float theta=0,N1=0,n1=12.00;

float Vog,Vig,Iig,Iog,Iref,PF=5,Vref;
uint8_t P_mode=0;




/************************************函数定义***********************************/
void Init_ALL(void);                   //初始化外设
void Init_data(void);          //初始化所有数据
float cac_rms(float x);        //求均方根

/*************************************主函数************************************/
int main(void)
{
    sys_cache_enable();                   // 打开L1-Cache  
    HAL_Init();                           // 初始化HAL库 
    sys_stm32_clock_init(160, 5, 2, 4);   // 设置时钟, 400Mhz 
    delay_init(400);                      // 延时初始化 
	  usart_init(115200);                   // 串口初始化 
	  Init_ALL();                           // 初始化所有外设 
    while (1)
    {

			  Key_val=key_scan(0);
			  if(Key_val==2)
				{
					 LCD_printf(20,line2,BLACK,WHITE,16,0,"%d  open  ",Key_val);
					 N1=1;
					 CtrlPWM8Outputs(1);
           
				}
				if(Key_val==5)
				{
					 LCD_printf(20,line2,BLACK,WHITE,16,0,"%d  close",Key_val);
           N1=0;
					 CtrlPWM8Outputs(0);
				
				}
				if(Key_val==1)
				{
	
					 mode++;
					 mode%=7;
				}

				if(mode==0)
				{
					if(Key_val==3) iloop_pi.Kp+=0.01;
          if(Key_val==4) iloop_pi.Kp-=0.01;  					
				}

				if(mode==1)
				{
					if(Key_val==3) {vloop_pi.Kp+=0.01;}
          if(Key_val==4) {vloop_pi.Kp-=0.01;} 		
				}
				if(mode==2)
				{
	
					if(Key_val==3) 
					{
						U_set+=0.5;
						U_PID.initial_value=U_set;
					}
					if(Key_val==4) 
					{
						U_set-=0.5;
						U_PID.initial_value=U_set;
					}
		
				}
				 if(mode==3)
				{
					if(Key_val==3) {N1+=0.1;}
          if(Key_val==4) {N1-=0.1;}
				}
				if(mode==4)
				{
					if(Key_val==3) U_flag++;
          if(Key_val==4) U_flag--;					
				}
				if(mode==5)
				{
	
			
				}
				 if(mode==6)
				{

				}
				if(U_flag==0|U_flag==1)
				{

				LCD_printf(20,line1,BLACK,WHITE,16,0,"mode:%d    ",mode);
				LCD_printf(20,line3,BLACK,WHITE,16,0,"Vi:%d     ",Vi);
				LCD_printf(20,line4,BLACK,WHITE,16,0,"Ii:%d     ",Ii);
				LCD_printf(20,line5,BLACK,WHITE,16,0,"Vo:%d     ",Vo);
				LCD_printf(20,line6,BLACK,WHITE,16,0,"Io:%d      ",Io);
				LCD_printf(20,line7,BLACK,WHITE,16,0,"U.kp:%.3f",vloop_pi.Kp);
				LCD_printf(20,line8,BLACK,WHITE,16,0,"U_flag:%d    ",U_flag);
				LCD_printf(20,line9,BLACK,WHITE,16,0,"h1:%f",h1);
				LCD_printf(20,line10,BLACK,WHITE,16,0,"PWM:%.3f",PWM);
			  LED1_TOGGLE(); //LED闪烁
        delay_ms(20);
				}
//				if(U_flag==2)
//				{
//				LCD_printf(20,line1,BLACK,WHITE,16,0,"mode:%d    ",mode);
//			  LED1_TOGGLE(); //LED闪烁
//        delay_ms(20);
//				}

		}
}
/*************************************其他函数************************************/
//外设初始化
void Init_ALL()
{
	  mpu_memory_protection();              // MPU初始化
    led_init();                           // 初始化LED 
	  MY_ADC_Init();                        // adc初始化
	  dac_init(1);                          // DAC初始化
	  dac_init(2);                          // DAC初始化
	  key_init();
	  INT_TIM2_Config();
	  TIM1_SPWM_Init(5000-1, 1 - 1);     // 200Mhz的计数频率 20Khz的周期 
	  TIM8_SPWM_Init(5000-1, 1 - 1);     // 200Mhz的计数频率 20Khz的周期 


    CtrlPWM1Outputs(0);                   // 启动PWM输出
    CtrlPWM8Outputs(0);                   // 启动PWM输出

	  LCD_Init();                           // 屏幕初始化
	  LCD_Fill(0,0,LCD_W,LCD_H,WHITE);      // 屏幕刷新 
    LCD_printf(20,line2,BLACK,WHITE,16,0,"%d  close",Key_val);	
}

/*************************************中断函数************************************/
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) //hal中断处理函数
{
    if (htim->Instance == TIM2)
    {
 
			
			  // 测量电流、电压

          Vi=AD_Value[0][0];
			Ii=AD_Value[0][1];
			  Vo=AD_Value[0][2];
			    Io=AD_Value[0][3];
			
				if(mode  == 1)
				{
//					TIM1->CCR1 = (Mid_Value);
//					TIM1->CCR2 = (Mid_Value);
//					TIM1->CCR3 = (Mid_Value);
//					TIM1->CCR4 = (Mid_Value);

					TIM8->CCR1 = (Mid_Value);
					TIM8->CCR2 = (Mid_Value);
					TIM8->CCR3 = (Mid_Value);
					TIM8->CCR4 = (Mid_Value);
				}
				
//		    dac_set_voltage(1,(Mid_Value + Cos_wave_u * Mid_Value *0.8)*3300/10000);//dac PA5
//		    dac_set_voltage(1,(out+1)*1500);//dac PA5
//				dac_set_voltage(2,(Ih+10)*100);//dac PA4				
		}
}
//最后一问还要改成一个电流环一个电压环，因为比值不同波形不一致
//严格依赖于电阻