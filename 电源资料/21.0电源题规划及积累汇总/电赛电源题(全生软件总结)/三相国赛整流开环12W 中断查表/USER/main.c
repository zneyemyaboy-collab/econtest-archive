/*系统头文件*/
#include "sys.h"
#include "delay.h"
#include "usart.h"
/*外设头文件*/
#include "led.h"
#include "pwm.h"
#include "OLED.h"
#include "key.h"
#include "adc.h"
#include "dac.h"
#include "timer.h"
/*算法头文件*/
#include "arm_math.h"
#include "pid.h"
#include "pfc.h"
#include "svpwm.h"
#include "pi.h"

/*参数变量*/
extern uint32_t ADC_VOL[7];   //adc采样
float kua=40.390117035;
float kub=40.2460343153;
float kuc=40.01287;
float kdc=38.6772609;
float kIa=2.70751182;
float kIb=2.70751182;
u8 Keynum,mode=0,flag_dcac=0,DCAC_mode=0,ACDC_mode=0,flag_boost=0;
float32_t uref = 3.3f / 4095.0f; 
uint16_t index_a=0,index_b=0,index_c=0;
/*自发变量*/
float32_t frequency=50;
float32_t index_step=1 ;//改频率的步进
float32_t Add_theta=value_2pi/400;   //角度增量
float32_t theta=0;                   //角度
float32_t angle_index = 0;  // 替换原来的theta
float32_t Udc=50;                    //输入电压

/*dq算法三相逆变*/
float32_t Uab,Ubc,Uca,Ia,Ib,Ic;         //三相电压电流
float32_t Ua,Ub,Uc;
float32_t Uag,Ubg,Ucg,Iag,Ibg,Icg;   //三相电压电流有效值
float32_t Ud=10,Uq=0,Ud_pid_out=0,Uq_pid_out=0;                //三相电压dq轴
//float32_t Ud_out=47.8,Uq_out=1.8,Id_out=44.6,Iq_out=-0.9;        //三相电压dq轴目标值

/* 优化后推荐值 */
float32_t Ud_out = 48.1;  // 降低2.3% (解耦调整)
float32_t Uq_out = -0.6;   // 清零无功分量
float32_t Id_out = 44;  // 降低4.7% (补偿线损)
float32_t Iq_out = 0.0;   // 清零无功分量

float32_t Uout_line=32;
float32_t Vd=0,Vq=0,theta_very;                 //PID输出

PID_TypeDef Uq_pid,Ud_pid;       //dq电压环
SVPWM_T svpwm_DCAC;//逆变svpwm调制
SVPWM_T svpwm_ACDC;//逆变svpwm调制

/*整流*/
float32_t Id=1,Iq=0;  //
float32_t Id_tar=10;

/*控制继电器*/
void swich_off();
void swich_on();
void change_Init();

float32_t cos_vola,cos_volb,cos_volc;//spwm ABC相

SOGI_PLL_DATA_DEF SOGI_U;

PI_TypeDef Uo_pid,Id_pid,Iq_pid;
uint32_t Uo_pidcount=0,Io_pidcount=0;


int main(void)
{ 
	//外设初始化
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
	delay_init(168);  //初始化延时函数
	uart_init(115200);	
	LED_Init();				//初始化LED端口 
	KEY_Init();       //初始化与按键连接的硬件接口	
	OLED_Init();		
	Dac_Init();
	init_trig_tables();//更新正弦码表
	TIM6_Configuration();	
	TIM1_PWM_Init(8400-1,1-1);//向上对齐
	TIM8_PWM_Init(8400-1,1-1);//向上对齐	
	Adc_Init();
	LED0;
	change_Init();

	//逆变电压环
	PI_clc(&Uo_pid);
  PI_Init(&Uo_pid,0.85,0.23,0.99,0.01);
	//Id的
	PI_clc(&Id_pid);
  PI_Init(&Id_pid,0.1,0.01,3,0.5);
	//Iq的
	PI_clc(&Iq_pid);
  PI_Init(&Iq_pid,0.1,0.01,3,0.5);	

	while(1)
	{
		//按键控制
		Keynum = KEY_Scan(0);
		if(Keynum == KEY1_PRES)
		{
			mode++;
			mode%=8;		
		}
		//开闭环逆变
		if(flag_dcac==1)OLED_Printf(64,52,OLED_6X8,"close-dcac ");
		else if(flag_dcac==0)OLED_Printf(64,52,OLED_6X8,"open-dcac ");
		if(flag_boost==1)OLED_Printf(0,52,OLED_6X8,"close-acdc ");
		else if(flag_boost==0)OLED_Printf(0,52,OLED_6X8,"open-acdc ");	
	
		if(mode==0)//DAAC模式 1
		{
			OLED_Printf(0,0,OLED_8X16,"DC-AC      ");
				if(Keynum == KEY2_PRES) {flag_dcac=1;}
				if(Keynum == KEY5_PRES) {flag_dcac=0;}			
				if(Keynum == KEY4_PRES)
				{
					TIM_CtrlPWMOutputs(TIM1, ENABLE);
					DCAC_mode=1;	
					Uo_pidcount=0;
				}
				if(Keynum == KEY3_PRES)
				{
					TIM_CtrlPWMOutputs(TIM1, DISABLE);
					DCAC_mode=0;	
					Uo_pidcount=0;
				}
		}
		if(mode==1)//Boost模式
		{
				OLED_Printf(0,0,OLED_8X16,"AC-DC     ");
				if(Keynum == KEY2_PRES) {flag_boost=1;}
				if(Keynum == KEY5_PRES) {flag_boost=0;}
				if(Keynum == KEY4_PRES)
				{
					swich_on();
					ACDC_mode=1;	
					TIM_CtrlPWMOutputs(TIM8, ENABLE);
					
				}
				if(Keynum == KEY3_PRES)
				{
					swich_off();
					ACDC_mode=0;
					TIM_CtrlPWMOutputs(TIM8, DISABLE);
						
				}
		}
		else if(mode==2)//
		{
				OLED_Printf(0,0,OLED_8X16,"Uline     ");
				if(Keynum == KEY2_PRES) Uout_line+=2;
				else if(Keynum == KEY5_PRES) Uout_line-=2;
				else if(Keynum == KEY4_PRES) Uout_line+=0.1;
				else if(Keynum == KEY3_PRES) Uout_line-=0.1;
		}	
		else if(mode==3)//
		{
				OLED_Printf(0,0,OLED_8X16,"Udq_out     ");                                                                                                                                                                                               
				if(Keynum == KEY2_PRES) Ud_out+=0.1;
				else if(Keynum == KEY5_PRES) Ud_out-=0.1;
				else if(Keynum == KEY4_PRES) Uq_out+=0.1;
				else if(Keynum == KEY3_PRES) Uq_out-=0.1;
		}
		
		else if(mode==4)//
		{
			OLED_Printf(0,0,OLED_8X16,"Idq_out      ");
				if(Keynum == KEY2_PRES) Id_out+=0.1;
				else if(Keynum == KEY5_PRES) Id_out-=0.1;
				else if(Keynum == KEY4_PRES) Iq_out+=0.1;
				else if(Keynum == KEY3_PRES) Iq_out-=0.1;
		}
		else if(mode==5)//调频率模式
		{
			OLED_Printf(0,0,OLED_8X16,"freq     ");
				if(Keynum == KEY2_PRES) frequency+=1;
				else if(Keynum == KEY5_PRES) frequency-=1;
				else if(Keynum == KEY4_PRES) frequency+=5;
				else if(Keynum == KEY3_PRES) frequency-=5;
			
			index_step = frequency  / 50.0f;  // 50Hz基准
		}
		else if(mode==6)
		{
			OLED_Printf(0,1,OLED_6X8,"Kua2+5-     ");
				if(Keynum == KEY2_PRES) kua+=0.1; 
				else if(Keynum == KEY5_PRES) kua-=0.1;
			OLED_Printf(0,9,OLED_6X8,"Kub4+3-     ");
				if(Keynum == KEY4_PRES) kub+=0.1;
				else if(Keynum == KEY3_PRES) kub-=0.1;
		}
		else if(mode==7)
		{
				OLED_Printf(0,0,OLED_8X16,"Udc     ");
				if(Keynum == KEY2_PRES) Udc+=1;
				else if(Keynum == KEY5_PRES) Udc-=1;
		}

		OLED_Printf(0,16,OLED_6X8,"Iag:%.2f  ",Iag);
		OLED_Printf(0,24,OLED_6X8,"Uag:%.2f  ",Uag);
		OLED_Printf(0,32,OLED_6X8,"freq:%.1f  ",frequency);
		OLED_Printf(0,40,OLED_6X8,"line:%.2f  ",Uout_line);
			

		OLED_Printf(64,0,OLED_6X8,"Ud:%.2f   ",Ud_out);
		OLED_Printf(64,8,OLED_6X8,"Uq:%.2f   ",Uq_out);
		OLED_Printf(64,16,OLED_6X8,"Id:%.2f   ",Id_out);
		OLED_Printf(64,24,OLED_6X8,"Iq:%.2f  ",Iq_out);
//		
		OLED_Printf(64,32,OLED_6X8,"PWM1:%d   ",DCAC_mode);
		OLED_Printf(64,40,OLED_6X8,"PWM2:%d   ",ACDC_mode);

		
	  OLED_Update();

	}
}


/*************************************中断函数************************************/
void TIM6_DAC_IRQHandler(void)
{
		static u8 count=0;
		float32_t c;
		 
		static	uint16_t j=0;
    if (TIM_GetITStatus(TIM6, TIM_IT_Update) != RESET)
    {
			          
        angle_index += index_step;  // 每次增加1个索引
        if(angle_index >= TRIG_TABLE_SIZE) angle_index = 0;
       
				
			  //获取三相电数据
			  Uab = (ADC_VOL[0]* uref - 1.65)* kua;//a电压//		ab
			  Ia = (ADC_VOL[1]* uref - 1.65)* kIa;//b电压			bc
			  Ib = (ADC_VOL[2]* uref - 1.65)* kIb;//b电压     ac
				Ic = 0;//计算ia ib
			
				Uag = cac_rms_Ua(Uab);

			  //I坐标变化
			  transform(Ia,Ib,Ic,angle_index,&Ud,&Uq);
							
			  //开环模式--三相逆变
			  if(flag_dcac==0) 		
				{
					svpwm(Ud_out,Uq_out,angle_index,Udc,&svpwm_DCAC);	
				}
				//开环整流
				if(flag_boost==0)
				{
					svpwm(Id_out,Iq_out,angle_index,Udc,&svpwm_ACDC);
				}
				
    				//闭环--三相逆变 做源
				if(flag_dcac==1) 
				{

					Uo_pidcount++;
					if(Uo_pidcount>=400) 
					{
						Uo_pidcount=0;
						Vd=IncPIDCal(&Uo_pid,Uag,Uout_line)*Udc;
					}
					svpwm(Vd,Vq,angle_index,Udc,&svpwm_DCAC);
				}	
				//整流电流环 dq 控制
//				if(flag_boost==1)
//				{
//						Io_pidcount++;
//					if(Uo_pidcount>=100) 
//					{
//						Io_pidcount=0;
//						Id=IncPIDCal(&Id_pid,Id,2);
//						Iq=IncPIDCal(&Iq_pid,Iq,0);
//					}
//					svpwm(Id,Iq,angle_index,Udc,&svpwm_DCAC);
//				}

				//PWM调制
        if(DCAC_mode==1)//逆变
				{
					TIM1->CCR1 = svpwm_DCAC.ta*8399;	
					TIM1->CCR2 = svpwm_DCAC.tb*8399;		
					TIM1->CCR3 = svpwm_DCAC.tc*8399;
				}
				 if(ACDC_mode==1)//整流
				{

					TIM8->CCR1 = svpwm_ACDC.ta*8399;//底板对应PWM6
					TIM8->CCR2 = svpwm_ACDC.tb*8399;//底板对应PWM5
					TIM8->CCR3 = svpwm_ACDC.tc*8399;//底板对应PWM4
				}
				DAC_SetChannel2Data(DAC_Align_12b_R,(sin_table[(uint16_t)angle_index]+1)*2047);			
				DAC_SetChannel1Data(DAC_Align_12b_R,svpwm_ACDC.ta*4095);
        TIM_ClearITPendingBit(TIM6, TIM_IT_Update); // 清除中断标志
    }
}


void change_Init()
{
	GPIO_InitTypeDef  GPIO_InitStructure;
  RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC, ENABLE); // 使能GPIOF时钟

  // GPIOC10, C11, C12 初始化设置
  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10| GPIO_Pin_11|GPIO_Pin_12;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;      // 普通输出模式
  GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;     // 推挽输出
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz; // 100MHz
  GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_DOWN;      // XIA拉
  GPIO_Init(GPIOC, &GPIO_InitStructure);            // 初始化
	
	GPIO_ResetBits(GPIOC, GPIO_Pin_10);
	GPIO_ResetBits(GPIOC, GPIO_Pin_11);
	GPIO_ResetBits(GPIOC, GPIO_Pin_12);
//  GPIO_SetBits(GPIOC, GPIO_Pin_10); // GPIOF9, F10设置高，灯灭
}

void swich_on()
{
	GPIO_SetBits(GPIOC, GPIO_Pin_10); // GPIOF9, F10设置高，灯灭
		GPIO_SetBits(GPIOC, GPIO_Pin_11); // GPIOF9, F10设置高，灯灭
		GPIO_SetBits(GPIOC, GPIO_Pin_12); // GPIOF9, F10设置高，灯灭
}
void swich_off()
{
	GPIO_ResetBits(GPIOC, GPIO_Pin_10);
	GPIO_ResetBits(GPIOC, GPIO_Pin_11);	
	GPIO_ResetBits(GPIOC, GPIO_Pin_12);
}		
//			cos_vola = arm_cos_f32(theta);  // 电流控制->电压波形
//      cos_volb = arm_cos_f32(theta - 2.094395102393195492);
//      cos_volc = arm_cos_f32(theta + 2.0943951023931954929);
//					    // 5. 直接生成整流器PWM
//    TIM8->CCR1 = (0.5f + 0.2f * cos_vola) * 8399;
//    TIM8->CCR2 = (0.5f + 0.2f * cos_volb) * 8399;
//    TIM8->CCR3 = (0.5f + 0.2f * cos_volc) * 8399;



//								//线电压转换dq
//				Ud_pid_out = Uout_line*0.8164965809277260327324;//  目标电压值*根号2/根号三//输出32线电压 就是
//			
//			  //PID控制三相逆变
//			  Ud_pid.initial_value=Ud_pid_out;
//				Ud_pid.current_value=Ud;

//				Uq_pid.initial_value=Uq_pid_out;
//				Uq_pid.current_value=Uq;

//				Vd += PID_count(&Ud_pid);
//				Vq += PID_count(&Uq_pid);

//				if(Vd>Udc) Vd=Udc;
//				else if(Vd<-Udc) Vd=-Udc;
//				if(Vq>Udc) Vq=Udc;
//				else if(Vq<-Udc) Vq=-Udc;