#include "private_ACAC_i.h"

#include "ACAC_i_correction.h"

#include "my_board.h"

//此处为变量自定义

float pwm_a;
float set_point_k=1.0f;
float uout;
float iout;
float uin;
float iin;
float iout2;
u32 time_cnt;
u8 TEST=0;
u8 KEY_NUM=0;
PI voltage_pid;
POWER_MEAS_SINE_ANALYZER AC_SIN;
void my_board_init(void);
void main_circle_func(void);
//***************************************//
//***************************************//
//***************************************//
//***************************************//
//***************************************//
//***************************************//
//自定义函数区
void my_board_init(void)
{	
    my_system_config();
    delay_ms(100);
    my_adc_init();
    PI_clc(&voltage_pid);
    KEY_Init();
   OLED_Init();
   OLED_Clear();
   LED_Init();
    PI_Init(&voltage_pid,0.1f,0.01f,0.95f,0.1f);
    POWER_MEAS_SINE_ANALYZER_reset(&AC_SIN);      
	POWER_MEAS_SINE_ANALYZER_config(&AC_SIN,20000,0,110,20); 
    my_pwm_init(MY_PWM_FREQUENCY,PWM_CHANNELA,ctrl_FREQUENTCY_DIV);
    voltage_pid.Output=0.8f;
time_cnt=0;
}
  void main_circle_func(void)
  {
      delay_ms(300);
      KEY_NUM=KEY_Scan(0);
      if(KEY_NUM==1)
     set_point_k+=0.01f;
       if(KEY_NUM==2)
       set_point_k-=0.01f;
      if(set_point_k<0.5f)
          set_point_k=0.5f;
      if(set_point_k>2.0f)
         set_point_k=2.0f;
      OLED_ShowNumf(0,0,uin,4,16);
      OLED_ShowNumf(0,2,AC_SIN.iRms,4,16);
      OLED_ShowNumf(0,4,AC_SIN.vRms,4,16);
      OLED_ShowNumf(0,6,set_point_k,4,16);
      if(iout>4.0f)
        LED1_ON;
      else
        LED1_OFF;
  }


void MY_IRQHandler(void)
{
      PWM_ClearITPendingBit();
     uout= MYBOARD_ADC2*BK2+BA2;
     uin = MYBOARD_ADC1*BK1+BA1;
     iout= MYBOARD_ADC4*BK4+BA4;
     iin = MYBOARD_ADC3*BK3+BA3;
     iout2= MYBOARD_ADC5*BK5+BA5;
       AC_SIN.i=iout;
     AC_SIN.v=uout;
	 POWER_MEAS_SINE_ANALYZER_run(&AC_SIN);
if(iout2>0)
    pwm_a=IncPIDCal(&voltage_pid,iout, set_point_k*iout2/(1+set_point_k)) ;
else
     pwm_a=IncPIDCal(&voltage_pid,-iout, -set_point_k*iout2/(1+set_point_k)) ;
    
  my_pwm_update(pwm_a,PWM_UPDATE_CHANNELA);
}




