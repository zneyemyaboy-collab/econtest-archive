/*******************单相逆变******************/
#include "stm32f4xx.h"                  
#include "delay.h"
#include "usart.h"
#include "spwm.h"
#include "lcd.h"
#include "pid.h"
#include "dac.h"
#include "adc.h"
#include "oled.h"
#include "pwm.h"
#include "key.h"
#include "timer.h"
#include "pfc.h"

/*******************函数定义区****************/
void Init_All(void);
void OLED_ShowMenu(void);

/*******************变量定义区****************/
float U1,I1,Ud;                  
float Io;                        
u8 Menu=0,mode=0;
PID_TypeDef PID;           // 稳压环
float Uref=3.3f/4095.0f;
float duty=0.5,duty2=0.1;
u8 DCDC_Openloop=0;
u8 DCDC_CloseLoop=0;
u32 Key_val;
u8 DCAC_State=0;

/*******************主函数区******************/
int main()
{
    Init_All();
    ADC123_Init();
//电池buck
    UPID_init(&PID);

    while(1)
    {        
        Key_val=KEY_Scan(0);
        
        if(Key_val==KEY1_PRES)
        {
            Menu++;
            if(Menu==2)
            {
                Menu=0;
            }
        }
        if(Menu==0)
        {
            if(Key_val==KEY4_PRES)
            {
                DCDC_Openloop=1;
                TIM_Cmd(TIM1,ENABLE);
            }
            if(Key_val==KEY3_PRES)
            {
                DCDC_Openloop=0;
                TIM_Cmd(TIM1,DISABLE);
            }
            if(Key_val==KEY2_PRES)
            {
                DCDC_CloseLoop=1;
            }
            if(Key_val==KEY5_PRES)
            {
                DCDC_CloseLoop=0;
            }            
        }
//        if(Menu==1)//光伏boost模式控制界面
//        {
//            if(Key_val==KEY2_PRES)
//            {
//                Boost_State=1;
//                TIM_Cmd(TIM8,ENABLE);
//            }
//            if(Key_val==KEY5_PRES)
//            {
//                Boost_State=0;
//                TIM_Cmd(TIM8,DISABLE);
//            }            
//        }

        OLED_ShowMenu();
        OLED_Update();
    }
}



void TIM3_IRQHandler()
{
    if(TIM_GetITStatus(TIM3,TIM_IT_Update)!=RESET)
    {		
        Ud=(ADC_GetConversionValue(ADC2)*Uref-1.65)*40/28.22f*31.65f/22.76f *24.0f; //充电电压
        U1=(ADC_GetConversionValue(ADC1)*Uref-1.65)*40/29.06f*32.45f/11.03f * 12.00f;
        I1=(ADC_GetConversionValue(ADC3)*Uref-1.65)*2; //电压源电压
		
        PID.current_value = U1;
        PID.initial_value = 15.1f;

        if(DCDC_CloseLoop)
        {
            duty += PID_count(&PID);
        }
		
		if(duty > 0.95)
			duty = 0.95;
		else if(duty < 0.05)
			duty = 0.05;

        PWM1_Out(duty);

//		if(duty>0.95)                                                
//            duty=0.95;                                                
//        else if(duty<0.1)                                           
//            duty=0.1;                                                                     

//        PWM4_Out(duty);
        
        
        TIM_ClearITPendingBit(TIM3,TIM_IT_Update);
    }
}

void Init_All()
{
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
    delay_init(168);
    LCD_Init();
    uart_init(115200);
    OLED_Init();
    KEY_Init();
    TIM1_SPWM_Init(8400-1,1-1);//定时器1初始化
//    TIM1_PWM_Init(8400-1,1-1);
    TIM8_PWM_Init(8400-1,1-1);
    TIM3_Int_Init(4200-1,1-1);//中断定时器3初始化
}

void OLED_ShowMenu(void)
{
    OLED_Printf(1,1,OLED_6X8,"Menu:%d",Menu);
    OLED_Printf(1,10,OLED_6X8,"DC:%d CL:%d",DCDC_Openloop,DCDC_CloseLoop);
    OLED_Printf(1,19,OLED_6X8,"duty:%.1f",duty);
    OLED_Printf(1,28,OLED_6X8,"Ud:%.2f",Ud);   
    OLED_Printf(1,37,OLED_6X8,"U1:%.2f",U1);
    OLED_Printf(1,46,OLED_6X8,"I1:%.2f",I1);
	OLED_Printf(1,46,OLED_6X8,"Io:%.2f",Io);
	OLED_Printf(1,46,OLED_6X8,"duty:%.2f",duty);

}
