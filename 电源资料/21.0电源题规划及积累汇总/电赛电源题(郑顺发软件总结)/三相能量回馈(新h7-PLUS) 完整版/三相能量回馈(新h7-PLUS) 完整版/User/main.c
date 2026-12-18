/************************************************
STM32H743 裸机电源开发
          HAL库版本
************************************************/
#include "main.h"
/***********************************中断函数&&核心控制************************************/

uint16_t Vab = 0,Ia=0,Ib;                     //交流电压的基波分量 
u16 Mid_Value = 2500;                //计数器中间值  10000/2 
uint8_t Key_val=0;
uint8_t mode=0;
uint8_t U_flag=0;
uint8_t fre=50;

float uref = 3.3f / 65536.0f;        //每个单位的数字值对应的电压值
float Cos_wave_u = 0;                  //余弦波形的值
float Add_theta=0;
float theta=0;
float PID_U,PID_I,PWM,PWM1,pwm;//分别为发挥部分(Vab电压外环，Ia电流外环,Id内环，Iq内环),基础部分 Vab电压外环
float Vabg,Iag,Ibg,Vref,Iref,I1ref;
float k=25.4;
float K=25.0f,N=39.0,n,i=0.94;
float mid_data,num,iq=0;

SVPWM U_svpwm,U_svpwm1;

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
		HAL_PWR_EnterSLEEPMode(PWR_MAINREGULATOR_ON, PWR_SLEEPENTRY_WFI);//低功耗模式，任意中断退出
	LCD_printf(20,line2,BLACK,WHITE,16,0,"ADC1:%d           ",AD_Value[0][0]);	
    LCD_printf(20,line3,BLACK,WHITE,16,0,"ADC2:%d           ",AD_Value[0][1]);	
    LCD_printf(20,line4,BLACK,WHITE,16,0,"ADC3:%d           ",AD_Value[0][2]);	
    LCD_printf(20,line4,BLACK,WHITE,16,0,"ADC4:%d           ",AD_Value[0][3]);	
    LCD_printf(20,line4,BLACK,WHITE,16,0,"ADC5:%d           ",AD_Value[0][4]);	

//		  OLED_Printf(0,0,OLED_6X8,"adc: %d",AD_Value[0][0]);
//		  OLED_Printf(0,2,OLED_6X8,"adc1: %d",AD_Value[0][1]);
//		  OLED_Printf(0,4,OLED_6X8,"adc2: %d",AD_Value[0][2]);

	}
}
/*************************************其他函数************************************/
//外设初始化
void Init_ALL()
{
	  mpu_memory_protection();              // MPU初始化
	  OLED_Init();
//	  OLED_Printf(0,0,OLED_6X8,"close: %d",Key_val);
//		  OLED_Printf(0,0,OLED_6X8,"close: %d",Key_val);

//    led_init();                           // 初始化LED 
	  MY_ADC_Init();                        // adc初始化
//	  dac_init(1);                          // DAC初始化
//	  dac_init(2);                          // DAC初始化
	  key_init();
	  INT_TIM2_Config();
	  TIM1_SPWM_Init(5000, 1 - 1);     // 200Mhz的计数频率 20Khz的周期 
		TIM8_SPWM_Init(5000, 1 - 1);     // 200Mhz的计数频率 20Khz的周期 
    CtrlPWM1Outputs(0);                   // 启动PWM输出
	  CtrlPWM8Outputs(0);                   // 启动PWM输出

	  LCD_Init();                           // 屏幕初始化
	  LCD_Fill(0,0,LCD_W,LCD_H,WHITE);      // 屏幕刷新 
    LCD_printf(20,line2,BLACK,WHITE,16,0,"%d  close",Key_val);	
}
//数据初始化
void Init_data()
{
	U_svpwm.Udc=50;
	U_svpwm1.Udc=50;
	n=20000/fre;
	Add_theta=2*PI/n;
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

float cac_rms2(float x)
{
    static float fs2 = 20000.0f;
    static float times2 = 0;
    static float sum2 = 0.0f;
    static float rms2 = 0.0f;
    float temp;

    temp = x * x;
    sum2 += temp;

    times2 += 1.0f;
    if (times2 >= fs2)
    {
        temp = sum2 / times2;
        rms2 = temp;
        times2 = fs2 - 1.0f;
        sum2 = rms2 * times2;
    }
    return sqrt(rms2);
}


/*************************************中断函数************************************/
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) //hal中断处理函数
{
    if (htim->Instance == TIM2)
    {

          Vab=AD_Value[0][0];
			    Ia=AD_Value[0][1];
					Ib=AD_Value[0][2];
			  // 计算电流电压实际值
			
			
		}
}