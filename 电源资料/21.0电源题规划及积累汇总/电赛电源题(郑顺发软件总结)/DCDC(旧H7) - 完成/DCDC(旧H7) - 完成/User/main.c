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
#include "mppt.h"
/************************************变量定义***********************************/

MPPT_PNO_F mppt;
uint16_t Vo = 0,Vi = 0,Ii=0;                     //交流电压的基波分量 
float D1,D2;                       //占空比控制
const float max=0.8;
float uref = 3.3f / 65536.0f;        //每个单位的数字值对应的电压值
u16 Mid_Value = 1250;                //计数器中间值  10000/2 
PID_TypeDef U_PID,I_PID;
float Cos_wave_u = 0;                  //余弦波形的值
uint8_t i=100;
uint8_t Key_val=0;
QPRController I_QPR;
PID_TypeDef I_PID;

float PID_I,PWM;
float k=1,n=1;//.421;//n为补偿系数1.433
float uq,ud;
float I_set=30,I_set1,I_all=4;
float U_set=17.5,U_set1;
uint8_t mode=0;


uint8_t U_flag=0;

float Add_theta=2*PI/400;
float theta=0,N=0.1;

float Vog,Vig,Iig,Iref,PF=1,Vref,Vref1;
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
	  Init_data();                          // 初始化所有数据  
    while (1)
    {

			  				LCD_printf(20,line1,BLACK,WHITE,16,0,"adc1:%d",AD_Value[0][0]);
			  				LCD_printf(20,line2,BLACK,WHITE,16,0,"adc2:%d",AD_Value[0][1]);
			  				LCD_printf(20,line3,BLACK,WHITE,16,0,"adc3:%d",AD_Value[0][2]);


		}
}
/*************************************其他函数************************************/
//外设初始化
void Init_ALL()
{
	  mpu_memory_protection();              // MPU初始化
    led_init();                           // 初始化LED 
//	  MY_ADC_Init();                        // adc初始化
	  dac_init(1);                          // DAC初始化
	  dac_init(2);                          // DAC初始化
	  key_init();
	  INT_TIM2_Config();
	  TIM1_SPWM_Init(2500-1, 1 - 1);     // 200Mhz的计数频率 20Khz的周期 
		//TIM8_SPWM_Init(2500-1, 1 - 1);     // 200Mhz的计数频率 20Khz的周期 
    //DeadTime_Set(0, 0x20);              // 占空比（主：0%，互补通道：100%）, 死区时间 20ns 
    CtrlPWM1Outputs(0);                   // 启动PWM输出
	  //CtrlPWM8Outputs(0);
	  LCD_Init();                           // 屏幕初始化
	  LCD_Fill(0,0,LCD_W,LCD_H,WHITE);      // 屏幕刷新 
    LCD_printf(20,line2,BLACK,WHITE,16,0,"%d  close",Key_val);	
//	adc_init();
}
//数据初始化
void Init_data()
{
    MPPT_PNO_F_init(&mppt);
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

    temp = x ;
    sum += temp;

    times += 1.0f;
    if (times >= fs)
    {
        temp = sum / times;
        rms = temp;
        times = fs - 1.0f;
        sum = rms * times;
    }
    return rms;
}
float cac_rms1(float x)
{
    static float fs1 = 20000.0f;
    static float times1 = 0;
    static float sum1 = 0.0f;
    static float rms1 = 0.0f;
    float temp;

    temp = x ;
    sum1 += temp;

    times1 += 1.0f;
    if (times1 >= fs1)
    {
        temp = sum1 / times1;
        rms1 = temp;
        times1 = fs1 - 1.0f;
        sum1 = rms1 * times1;
    }
    return rms1;
}
float cac_rms2(float x)
{
    static float fs2 = 20000.0f;
    static float times2 = 0;
    static float sum2 = 0.0f;
    static float rms2 = 0.0f;
    float temp;

    temp = x ;
    sum2 += temp;

    times2 += 1.0f;
    if (times2 >= fs2)
    {
        temp = sum2 / times2;
        rms2 = temp;
        times2 = fs2 - 1.0f;
        sum2 = rms2 * times2;
    }
    return rms2;
}
/*************************************中断函数************************************/
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) //hal中断处理函数
{
    if (htim->Instance == TIM2)
    {
 
			
			  // 测量电流、电压

          Vi=AD_Value[0][0];
			    Vo=AD_Value[0][1];
					Ii=AD_Value[0][2];

//			  // 计算电流电压实际值
//			  Vig = (Vi * uref-1.65)*38.87;
//			  Vog = (Vo * uref-1.65)*39.24;
//				Iig = (Ii * uref-1.65)*5.46;
//Vref=cac_rms2(Vig);Vref1=cac_rms1(Vog);Iref=cac_rms(Iig);
////			U_PID.initial_value =20;
//				U_PID.current_value=Vref;
//				PWM+=PID_count(&U_PID);
//if(PWM<=0)PWM=0;
//if(PWM>=1)PWM=1;
//I_PID.current_value=Vref1;
//PID_I+=PID_count(&I_PID);
//if(PID_I>=1)PID_I=1;
//if(PID_I<=0)PID_I=0;
//				//双极性调制
//			  if(PWM_flag==1&&(U_flag==0))
//				{
//					TIM1->CCR1 = Mid_Value*2*N ;
////					TIM1->CCR2 = Mid_Value*2*0.5 ;

////				升压倍数==1/(1-d); d为占空比d=1-1/m;m为升压倍数



//				}
//				else if(PWM_flag==1&&(U_flag==1))
//				{			
//					if(i==100)
//					{
//					mppt.Ipv=Iref;mppt.Vpv=Vref;
//			MPPT_PNO_F_FUNC(&mppt);
//			 U_PID.initial_value =mppt.VmppOut;
//						i=0;
//					}
//					TIM1->CCR1 = Mid_Value*2*PWM;
//					TIM1->CCR2 = Mid_Value*2*(1-PID_I);
//i++;



//				}
//				else if(PWM_flag==1&&(U_flag==2))
//				{

//	
//				}
////				else if(PWM_flag==1&&(U_flag==3))
////				{
//		
////				}
//				
////				//查看是否锁相完成
////		      dac_set_voltage(1,(Mid_Value + Cos_wave_u * Mid_Value *0.8)*3300/10000);//dac PA5

//				dac_set_voltage(2,( Mid_Value + Cos_wave_u * PID * 100)*3300/10000);//dac PA4				
		}
}
