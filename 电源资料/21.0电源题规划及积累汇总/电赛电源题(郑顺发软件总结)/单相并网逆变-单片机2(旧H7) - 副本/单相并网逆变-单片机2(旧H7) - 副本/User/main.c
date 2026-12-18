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

/************************************变量定义***********************************/
SOGI_PLL_DATA_DEF spll_data_U;         //锁相环数据

uint16_t Vac = 0,Vacac = 0,Io=0;                     //交流电压的基波分量 

float uref = 3.3f / 65536.0f;        //每个单位的数字值对应的电压值
u16 Mid_Value = 2500;                //计数器中间值  10000/2 

float Cos_wave_u = 0;                  //余弦波形的值

uint8_t Key_val=0;

PID_TypeDef U_PID,I_PID;
QPRController I_QPR;
float PID_U,PID_I,PWM;
float I_all=4,k=1;

float U_set=24,I_set=2,I_set1;

uint8_t mode=0;
float K=38.4f,N=4.6f;

uint8_t U_flag=0;

float Add_theta=2*PI/400;
float theta=0;

float Vacg,Vacacg,Iog;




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
	  Init_data();                          // 初始化所有数据  
	I_set1=I_set*sqrt(2);
    while (1)
    {

			  Key_val=key_scan(0);
			  if(Key_val==2)
				{
					 LCD_printf(20,line2,BLACK,WHITE,16,0,"%d  open  ",Key_val);
					 CtrlPWM1Outputs(1);         
				}
				if(Key_val==5)
				{
					 LCD_printf(20,line2,BLACK,WHITE,16,0,"%d  close",Key_val);
					 CtrlPWM1Outputs(0);         
				}
				if(Key_val==1)
				{
					 mode++;
					 mode%=5;
				}

				if(mode==0)
				{
					if(Key_val==3) K+=0.001;
          if(Key_val==4) K-=0.001;  					
				}

				if(mode==1)
				{
					if(Key_val==3) N+=0.1;
          if(Key_val==4) N-=0.1; 
				}
				if(mode==2)
				{
	
					if(Key_val==3) 
					{ I_all+=0.1;
						I_set=I_all/((k+1)*1.0f);

						I_set1=I_set*sqrt(2);
					}
          if(Key_val==4)
          { I_all-=0.1;	
						I_set=I_all/((k+1)*1.0f);
			I_set1=I_set*sqrt(2);
					} 					
				}
				 if(mode==3)
				{
					if(Key_val==3) 
					{ k+=0.1;
						I_set=I_all/((k+1)*1.0f);
		I_set1=I_set*sqrt(2);
					}
          if(Key_val==4)
          { k-=0.1; 
						I_set=I_all/((k+1)*1.0f);
     I_set1=I_set*sqrt(2);
					} 
				}
				if(mode==4)
				{
					if(Key_val==3) U_flag++;
          if(Key_val==4) U_flag--;					
				}

				if(U_flag==0||U_flag==1)
				{
				LCD_printf(20,line1,BLACK,WHITE,16,0,"mode:%d    ",mode);
				LCD_printf(20,line3,BLACK,WHITE,16,0,"PWM:%d    ",PWM_flag);
				LCD_printf(20,line4,BLACK,WHITE,16,0,"U_set:%.2f    ",U_set);
				LCD_printf(20,line5,BLACK,WHITE,16,0,"kp:%.3f    ",U_PID.kp);
				LCD_printf(20,line6,BLACK,WHITE,16,0,"K:%.3f",K);
				LCD_printf(20,line7,BLACK,WHITE,16,0,"N:%f",N);
				LCD_printf(20,line8,BLACK,WHITE,16,0,"U_flag:%d    ",U_flag);
				LCD_printf(20,line9,BLACK,WHITE,16,0,"uac:%f",U_PID.current_value);
				LCD_printf(20,line10,BLACK,WHITE,16,0,"vac:%f",Vacg);
			  LED1_TOGGLE(); //LED闪烁
        delay_ms(20);
				}
				if(U_flag==3||U_flag==2)
				{
				LCD_printf(20,line1,BLACK,WHITE,16,0,"mode:%d    ",mode);
				LCD_printf(20,line3,BLACK,WHITE,16,0,"PWM:%d    ",PWM_flag);
				LCD_printf(20,line4,BLACK,WHITE,16,0,"I_set:%.2f    ",I_set);
				LCD_printf(20,line5,BLACK,WHITE,16,0,"I_all:%.3f    ",I_all);
				LCD_printf(20,line6,BLACK,WHITE,16,0,"k:%f    ",k);
				LCD_printf(20,line7,BLACK,WHITE,16,0,"N:%f    ",N);
				LCD_printf(20,line8,BLACK,WHITE,16,0,"U_flag:%d    ",U_flag);
				LCD_printf(20,line9,BLACK,WHITE,16,0,"I_ref:%f",I_PID.current_value);
				LCD_printf(20,line10,BLACK,WHITE,16,0,"Iog:%f",Iog);
			  LED1_TOGGLE(); //LED闪烁
        delay_ms(20);
				}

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
	  TIM1_SPWM_Init(5000, 1 - 1);     // 200Mhz的计数频率 20Khz的周期 
    //DeadTime_Set(0, 0x20);              // 占空比（主：0%，互补通道：100%）, 死区时间 20ns 
    CtrlPWM1Outputs(0);                   // 启动PWM输出
	  LCD_Init();                           // 屏幕初始化
	  LCD_Fill(0,0,LCD_W,LCD_H,WHITE);      // 屏幕刷新 
    LCD_printf(20,line2,BLACK,WHITE,16,0,"%d  close",Key_val);	
}
//数据初始化
void Init_data()
{
	  sogi_pll_init(&spll_data_U, 50 * value_2pi, 0.00005f); // 锁相环初始化
	  QPR_Init(&I_QPR, 0.1, 500,value_2pi ,50 * value_2pi, 0.00005f);
		IPID_init(&I_PID);
	  I_PID.initial_value = I_set;
		UPID_init(&U_PID);
	  U_PID.initial_value = U_set;
}

//计算求均方根
float cac_rms(float x)
{
    static float fs = 20000.0f;
    static float times = 0;
    static float sum = 0.0f;
    static float rms = 0.0f;
    float temp;

    temp = x * x;
    sum += temp;

    times += 1.0f;
    if (times >= fs)
    {
        temp = sum / times;
        rms = temp;
        times = fs - 1.0f;
        sum = rms * times;
    }
    return sqrt(rms);
}
float cac_rms1(float x)
{
    static float fs1 = 20000.0f;
    static float times1 = 0;
    static float sum1 = 0.0f;
    static float rms1 = 0.0f;
    float temp;

    temp = x * x;
    sum1 += temp;

    times1 += 1.0f;
    if (times1 >= fs1)
    {
        temp = sum1 / times1;
        rms1 = temp;
        times1 = fs1 - 1.0f;
        sum1 = rms1 * times1;
    }
    return sqrt(rms1);
}
/*************************************中断函数************************************/
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) //hal中断处理函数
{
    if (htim->Instance == TIM2)
    {
			  theta+=Add_theta;
			  if(theta>2*PI) theta=0;
			
			  // 测量电流、电压

          Vac=AD_Value[0][0];
					Io=AD_Value[0][1];
			  // 计算电流电压实际值
			  Vacg = (Vac * uref-1.65)*K;
				Iog = (Io * uref-1.69)*N;//或(a1*I_set1*cosf(theta)+b1)

			  // 计算电流电压角度
			  spll_sogi_func(&spll_data_U, Vacg);	
				if(U_flag==3 ) Cos_wave_u = cosf(spll_data_U.theta);			
				if( U_flag==1||U_flag==2||U_flag==0) Cos_wave_u = cosf(theta);
				U_PID.current_value=cac_rms(Vacg);

				I_PID.current_value=cac_rms1(Iog);
				PWM=QPR_Update(&I_QPR,Cos_wave_u-Iog/I_set1);
				
				//双极性调制
			  if(PWM_flag==1&&(U_flag==0))
				{
						TIM1->CCR1 = Mid_Value + Cos_wave_u * Mid_Value *U_set/50.0;
						TIM1->CCR2 = Mid_Value - Cos_wave_u * Mid_Value *U_set/50.0;
				}
				else if(PWM_flag==1&&(U_flag==1))
				{
					  if (PID_U > 50) PID_U = 50;
						if (PID_U < 10) PID_U = 10;
						TIM1->CCR1 = Mid_Value + Cos_wave_u * PID_U *50;
						TIM1->CCR2 = Mid_Value - Cos_wave_u * PID_U *50;						
				}
				else if(PWM_flag==1&&(U_flag==2))
				{
					  if(PWM>50)PWM=50;
				    if(PWM<-50)PWM=-50;
						TIM1->CCR1 = Mid_Value + PWM*40;
						TIM1->CCR2 = Mid_Value - PWM*40;					
				}
				else if(PWM_flag==1&&(U_flag==3))
				{
					  if(PWM>50)PWM=50;
				    if(PWM<-50)PWM=-50;
						TIM1->CCR1 = Mid_Value + PWM*40;
						TIM1->CCR2 = Mid_Value - PWM*40;
				}
	

//				//查看是否锁相完成
		      dac_set_voltage(1,(Mid_Value + Cos_wave_u * Mid_Value * U_set/50.0)*3300/10000);//dac PA5
//				dac_set_voltage(2,( Mid_Value + Cos_wave_u * PID * 100)*3300/10000);//dac PA4				
		}
}
