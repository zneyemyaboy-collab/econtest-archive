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
SOGI_PLL_DATA_DEF spll_data_U,spll_data_I;         //锁相环数据

uint16_t Vac = 0,Iac = 0;                     //交流电压的基波分量 

float uref = 3.3f / 65536.0f;        //每个单位的数字值对应的电压值
float temp_theta = 0.0f;             //锁相环角度
u16 Mid_Value = 5000;                //计数器中间值  10000/2 

float Cos_wave_u = 0;                  //余弦波形的值
float Cos_wave_i = 0;                  //余弦波形的值

uint8_t Key_val=0;
uint16_t arr1,arr2;

uint8_t I_loop=0;

PI_CONTROLLER I_PID;

float power_set=1,power_factor;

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
			  Key_val=key_scan(0);
			  if(Key_val==2)
				{
					 LCD_printf(20,line2,BLACK,WHITE,16,0,"%d  open  ",Key_val);
					 CtrlPWM8Outputs(1);         
				}
				if(Key_val==5)
				{
					 LCD_printf(20,line2,BLACK,WHITE,16,0,"%d  close",Key_val);
					 CtrlPWM8Outputs(0);         
				}
				if(Key_val==3) I_loop=1;
				if(Key_val==4) I_loop=0;
				
				LCD_printf(20,line3,BLACK,WHITE,16,0,"PWM:%d    ",PWM_flag);
				LCD_printf(20,line4,BLACK,WHITE,16,0,"I_flag:%d    ",I_loop);
				LCD_printf(20,line5,BLACK,WHITE,16,0,"PF:%d    ",power_factor);
				LCD_printf(20,line6,BLACK,WHITE,16,0,"Vac:%.2f    ",Vac);
				LCD_printf(20,line7,BLACK,WHITE,16,0,"Iac:%.2f    ",Iac);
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
	  dac_init(1);                           // DAC初始化
	  dac_init(2);                           // DAC初始化
	  key_init();
	  INT_TIM2_Config();
	  TIM8_SPWM_Init(10000 - 1, 1 - 1);     // 200Mhz的计数频率 20Khz的周期 
    //DeadTime_Set(0, 0x20);              // 占空比（主：0%，互补通道：100%）, 死区时间 20ns 
    CtrlPWM8Outputs(0);                   // 启动PWM输出
	  LCD_Init();                           // 屏幕初始化
	  LCD_Fill(0,0,LCD_W,LCD_H,WHITE);      // 屏幕刷新 
    LCD_printf(20,line2,BLACK,WHITE,16,0,"%d  close",Key_val);	
}
//数据初始化
void Init_data()
{
	  sogi_pll_init(&spll_data_U, 50 * value_2pi, 0.00005f); // 锁相环初始化
	  sogi_pll_init(&spll_data_I, 50 * value_2pi, 0.00005f); // 锁相环初始化
	  pi_init(&I_PID, 1.0, 0.01, 0.00005f, -1.0, 1.0, -0.5, 0.5);
}
//求均方根
float cac_rms(float x)
{
    static float fs = 4000.0f;
    static float times = 0;
    static float sum = 0.0f;
    static float rms = 0.0f;
    float temp;

    temp = x * x;
    sum += temp;

    times += 1.0f;
    if (times >= fs)
    {
        rms = sqrt(sum / times); // 计算均方根
        times = fs - 1.0f;
        sum = 0.0f; // 重置 sum
    }
    return rms;
}
/*************************************中断函数************************************/
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) //hal中断处理函数
{
    if (htim->Instance == TIM2)
    {
        float Vacg,Iacg;
			
			  // 测量电流、电压
				Vac=adc_get_result(ADC_CHANNEL_17);
			  Iac=adc_get_result(ADC_CHANNEL_14);
			  // 计算电流电压实际值
				Vacg= (Vac * uref - 1.625) * 31.2;
				Iacg= (Iac * uref - 1.65) * 24;
			  // 计算电流电压角度
			  spll_sogi_func(&spll_data_U, Vacg);
			  spll_sogi_func(&spll_data_I, Iacg);
				Cos_wave_u = cosf(spll_data_U.theta);
				Cos_wave_i = cosf(spll_data_I.theta);
			  // 计算相位差
			  float v_phase = spll_data_U.theta;
        float i_phase = spll_data_I.theta;
        float phase_dif = v_phase - i_phase;
        if (phase_dif > M_PI)
            phase_dif -= 2 * M_PI;
        else if (phase_dif < -M_PI)
            phase_dif += 2 * M_PI;
        // 计算功率因数
        power_factor = cosf(phase_dif);
				
				float PID = pi_controller(&I_PID,power_set,power_factor);
				
			  arr1 = Mid_Value + Cos_wave_u * Mid_Value * 0.95;
			  arr2 = Mid_Value + Cos_wave_u * Mid_Value * 0.95 * PID; 
				
			  if(PWM_flag==1&&I_loop==0)
				{
					TIM8->CCR2 = TIM8->CCR1 = arr1;
				}
				else if(PWM_flag==1&&I_loop==1)
				{
					TIM8->CCR2 = TIM8->CCR1 = arr2;
				}
				
        dac_set_voltage(1,arr1*3300/10000);;//dac查看是否锁相完成 PA4
        dac_set_voltage(2,arr1*3300/10000);;//dac查看是否锁相完成 PA5					
		}
}
