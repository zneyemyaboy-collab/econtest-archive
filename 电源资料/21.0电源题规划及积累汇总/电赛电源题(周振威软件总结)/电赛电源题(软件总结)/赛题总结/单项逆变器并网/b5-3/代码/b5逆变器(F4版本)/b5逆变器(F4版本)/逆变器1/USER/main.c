/*************************************头文件************************************/
#include "sys.h"
#include "delay.h"
#include "led.h"
#include "key.h"
#include "math.h"
#include "arm_math.h"
#include "oled.h"
#include "adc.h"
#include "pfc.h"
#include "spwm.h"
#include "pid.h"
#include "dac.h"

/************************************变量定义***********************************/
PID_TypeDef pid_voltage_loop, pid_current_loop;//电压环,电流环初始化

SOGI_PLL_DATA_DEF spll_data;         //锁相环数据
float32_t deta_theta=0;              //锁相环角度

float32_t PID = 35, IPID = 35;   //调压系数
float32_t U_set=24*1.414;        //电压期望值
float32_t I_set=2*1.414;         //电流期望值
float32_t vdc = 40.0f;           //母线电压

float32_t vrms  = 0;  //交流电压有效值 
float32_t iacs  = 0;  //直流电压有效值 
float32_t vacgs = 0;  //交流电压的基波分量 

float32_t uref = 3.3f / 4095.0f;  //每个单位的数字值对应的电压值

float32_t temp_theta = 0.0f;          //锁相环角度
u16 Mid_Value = 4200;                 //计数器中间值  8400/2 
float32_t Cos_wave = 0;               //余弦波形的值
u16 max_Value = 30;                   //(8400*U_set/vdc-Mid_Value)+1

u16 flagpwm = 0;                      //是否启用spwm
u16 flagloop = 0;                     //是否启用电流环      

u8 key_val=0;                         //按键控制
u8 mian_mode=0;                       //主菜单标志位
u8 Submenu_mode=0;                    //子菜单标志位

/************************************函数定义***********************************/
void Init_ALL(void);                   //初始化外设
void Init_data(void);                  //初始化所有数据
void User_UpdataUI(void);              //初始化界面
void UPI_menu(void);                   //电压环参数条件界面
void IPI_menu(void);                   //电流环参数调节界面
void KeyUp_Contral(void);              //按键+控制
void KeyDown_Contral(void);            //按键-控制
void UI_Contral(void);                 //界面控制
void UI_Refresh(void);                 //界面刷新
float32_t cac_rms(float32_t x);        //计算求均方根

/*************************************主函数************************************/
int main(void)
{
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
    delay_init(168);    
    Init_ALL();
		//Init_data();
	  //User_UpdataUI();
    while (1)
    {
			  //UI_Contral();
			  //UI_Refresh();
        LED0 = !LED0;
        LED1 = !LED1;
			  delay_ms(20);
	  }
}
/*************************************其他函数************************************/
//外设初始化
void Init_ALL()
{
	  LED_Init();                //初始化LED
    KEY_Init();                //初始化按键
    OLED_Init();	             //初始化OLED屏幕
	  //Dac1_Init();               //初始化DAC
    //ADC123_Init();             //初始化ADC
	  Sin_out(50,20000);
    TIM1_SPWM_Init(8400,1);   // 20k载波频率   默认关闭
}
//数据初始化
void Init_data()
{
	  sogi_pll_init(&spll_data, 50 * value_2pi, 0.00005f); // 锁相环初始化
    PID_init(&pid_voltage_loop);    // 初始化结构体电压环
	  VB_PID_init(&pid_current_loop); // 初始化结构体电流环
}
//初始化界面
void User_UpdataUI()
{
	  mian_mode=1;
	  Submenu_mode=1;
	  OLED_Clear();
	  OLED_ShowString(1,2,"Flagloop:");
	  OLED_ShowNum(1,11,flagloop,1);
	  OLED_ShowString(2,2,"SPWM:");
	  OLED_ShowNum(2,7,flagpwm,1);
	  OLED_ShowString(3,2,"UPI_menu");
	  OLED_ShowString(4,2,"IPI_menu");
	  OLED_ShowString(mian_mode,1,"*");
}
//电压环界面
void UPI_menu()
{
	  mian_mode=2;
	  Submenu_mode=2;
	  OLED_Clear();
	  OLED_ShowString(1,4,"UPI_menu");
	  OLED_Printf(2,2,"KP:%.2f",pid_voltage_loop.kp);
	  OLED_Printf(3,2,"KI:%.3f",pid_voltage_loop.ki);
	  OLED_Printf(4,2,"Uset:%.2f",pid_voltage_loop.initial_value);
	  OLED_ShowString(mian_mode,1,"*");
}
//电流环界面
void IPI_menu()
{
	  mian_mode=2;
	  Submenu_mode=3;
	  OLED_Clear();
	  OLED_ShowString(1,4,"IPI_menu");
	  OLED_Printf(2,2,"KP:%.2f",pid_current_loop.kp);
	  OLED_Printf(3,2,"KI:%.3f",pid_current_loop.ki);
	  OLED_Printf(4,2,"Iset:%.2f",pid_current_loop.initial_value);
	  OLED_ShowString(mian_mode,1,"*");
}
//按键+控制
void KeyUp_Contral()               
{
	 //启用电流环
	 if(mian_mode==1&&Submenu_mode==1) flagloop=1;
	 //启动spwm
	 if(mian_mode==2&&Submenu_mode==1) 
	 {
		 flagpwm=1;
		 TIM_CtrlPWMOutputs(TIM1, ENABLE);
	 }
	 //进入电压环调节
	 if(mian_mode==3&&Submenu_mode==1) UPI_menu();
	 if(mian_mode==2&&Submenu_mode==2) pid_voltage_loop.kp+=0.05;
	 if(mian_mode==3&&Submenu_mode==2) pid_voltage_loop.ki+=0.01;
	 if(mian_mode==4&&Submenu_mode==2) pid_voltage_loop.initial_value+=0.05;
	 //进入电流环调节
	 if(mian_mode==4&&Submenu_mode==1) IPI_menu();
	 if(mian_mode==2&&Submenu_mode==3) pid_current_loop.kp+=0.05;
	 if(mian_mode==3&&Submenu_mode==3) pid_current_loop.ki+=0.01;
	 if(mian_mode==4&&Submenu_mode==3) pid_current_loop.initial_value+=0.25;
}
//按键-控制
void KeyDown_Contral()               
{
	 //关闭电流环
	 if(mian_mode==1&&Submenu_mode==1) flagloop=0;
	 //关闭spwm
	 if(mian_mode==2&&Submenu_mode==1) 
	 {
		 flagpwm=0;
		 TIM_CtrlPWMOutputs(TIM1, DISABLE);
	 }
	 //进入电压环调节
	 if(mian_mode==2&&Submenu_mode==2) pid_voltage_loop.kp-=0.05;
	 if(mian_mode==3&&Submenu_mode==2) pid_voltage_loop.ki-=0.01;
	 if(mian_mode==4&&Submenu_mode==2) pid_voltage_loop.initial_value-=0.05;
	 //进入电流环调节
	 if(mian_mode==2&&Submenu_mode==3) pid_current_loop.kp-=0.05;
	 if(mian_mode==3&&Submenu_mode==3) pid_current_loop.ki-=0.01;
	 if(mian_mode==4&&Submenu_mode==3) pid_current_loop.initial_value-=0.25;
}
//界面控制
void UI_Contral()
{
	  key_val=KEY_Scan(0);
	  switch (key_val)
		{
			case KEY1_PRES:
				KeyUp_Contral();
				break;
			case KEY2_PRES:
				KeyDown_Contral();
				break;
			case KEY3_PRES:
				mian_mode++;
			  if(Submenu_mode==1)
				{
			    if(mian_mode>4) 
					{
						OLED_ShowString(4,1," "); 
						mian_mode=1;
					}
					OLED_ShowString(mian_mode,1,"*");
					OLED_ShowString(mian_mode-1,1," "); 
				}	
        else
				{ 
					if(mian_mode>4)
					{
						OLED_ShowString(4,1," "); 
						mian_mode=2;
					}
					OLED_ShowString(mian_mode,1,"*");
					OLED_ShowString(mian_mode-1,1," "); 
				}
				break;
			case KEY4_PRES:
				mian_mode--;
			  if(Submenu_mode==1)
				{
			    if(mian_mode<1)
					{
						OLED_ShowString(1,1," "); 
						mian_mode=4;
					}
					OLED_ShowString(mian_mode,1,"*");
					OLED_ShowString(mian_mode+1,1," "); 
				}	
        else
				{ 
					if(mian_mode<2)
					{
						OLED_ShowString(1,1," "); 
						mian_mode=4;
					}
					OLED_ShowString(mian_mode,1,"*");
					OLED_ShowString(mian_mode+1,1," "); 
				}					
				break;
			case KEY5_PRES:
				User_UpdataUI();
				break;
			default:
				delay_ms(20);
				break;
		}
}
//界面刷新
void UI_Refresh()
{
	 if(Submenu_mode==1)
	 {
		  OLED_ShowString(1,2,"Flagloop:");
			OLED_ShowNum(1,11,flagloop,1);
			OLED_ShowString(2,2,"SPWM:");
			OLED_ShowNum(2,7,flagpwm,1);
			OLED_ShowString(3,2,"UPI_menu");
			OLED_ShowString(4,2,"IPI_menu");
			OLED_ShowString(mian_mode,1,"*");
	 }
	  if(Submenu_mode==2)
	 {
		  OLED_ShowString(1,4,"UPI_menu");
			OLED_Printf(2,2,"KP:%.2f",pid_voltage_loop.kp);
			OLED_Printf(3,2,"KI:%.3f",pid_voltage_loop.ki);
			OLED_Printf(4,2,"Uset:%.2f",pid_voltage_loop.initial_value);
			OLED_ShowString(mian_mode,1,"*");
	 }
	  if(Submenu_mode==3)
	 {
		  OLED_ShowString(1,4,"IPI_menu");
			OLED_Printf(2,2,"KP:%.2f",pid_current_loop.kp);
			OLED_Printf(3,2,"KI:%.3f",pid_current_loop.ki);
			OLED_Printf(4,2,"Iset:%.2f",pid_current_loop.initial_value);
			OLED_ShowString(mian_mode,1,"*");
	 }
}
//计算求均方根
float32_t cac_rms(float32_t x)
{
    static float32_t fs = 4000.0f;
    static float32_t times = 0;
    static float32_t sum = 0.0f;
    static float32_t rms = 0.0f;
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

/************************************中断函数***********************************/
void TIM1_UP_TIM10_IRQHandler() // TIM1中断
{
	  static uint16_t i;
    if (TIM_GetITStatus(TIM1, TIM_IT_Update) != RESET)
    {
					u16 vrm = ADC_GetConversionValue(ADC1);  // 获取交流电压锁相
					u16 iac = ADC_GetConversionValue(ADC2);  // 获取交流电流有效值
					u16 vacg = ADC_GetConversionValue(ADC3); // 获取交流电压有效值
			
					vrms =  vrm * uref * 10.53;
					iacs = (iac * uref - 1.63) * 4 ;
  				vacgs= (vacg * uref - 1.625) * 31.2;
			
					if(flagloop==0)
					{
						  if (PID > 42) PID = 42;
							if (PID < 5) PID = 5;
							pid_voltage_loop.current_value = vrms; // 电压环
							PID = PID_count(&pid_voltage_loop);
							spll_sogi_func(&spll_data, vacgs);
							Cos_wave = arm_cos_f32(spll_data.theta);
							TIM1->CCR1 = Mid_Value + Cos_wave * 100 * PID ;
							TIM1->CCR2 = Mid_Value + Cos_wave * 100 * PID ;
					}
					else
					{
							if (IPID > 42) IPID = 42;
							if (IPID < 5) IPID = 5;
						  pid_current_loop.current_value = cac_rms(iacs); // 电流环
							IPID = PID_count(&pid_current_loop);
							spll_sogi_func(&spll_data, vacgs);
							Cos_wave = arm_cos_f32(spll_data.theta);
							TIM1->CCR1 = Mid_Value + Cos_wave * 100 * IPID ;
							TIM1->CCR2 = Mid_Value + Cos_wave * 100 * IPID ;
					} 	
					
					Dac1_Set_Vol((Mid_Value + Cos_wave * 100 * PID)*3000/9000);//dac查看是否锁相完成
    }
	  TIM_ClearITPendingBit(TIM1, TIM_IT_Update);
}
