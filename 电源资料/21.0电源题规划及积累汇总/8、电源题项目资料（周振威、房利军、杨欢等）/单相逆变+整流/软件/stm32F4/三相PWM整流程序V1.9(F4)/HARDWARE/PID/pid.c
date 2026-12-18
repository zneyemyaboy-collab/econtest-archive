#include "pid.h"

PID_TypeDef  PllLoop;
PID_TypeDef  PID_DCAC_Id;
PID_TypeDef  PID_DCAC_Iq;

PID_TypeDef PID_ACDC_V;  //定义电压的结构体
PID_TypeDef PID_DCDC_V;  //定义电压的结构体
PID_TypeDef PID_DCDC_I;  //定义电流的结构体

void PID_Init(void)    //PID参数初始化
  {
   
		PllLoop.Kp = 8;//PLL_KP;  96
	  PllLoop.Ki = 1;//PLL_KI;  0.2
		PllLoop.Result_max = 2000;
		PllLoop.Result_min = -2000;
		
		
		PID_DCAC_Id.Kp = 1.2;     //5.5
		PID_DCAC_Id.Ki = 0.05;  //0.05
		PID_DCAC_Id.Kd = 0;     //0
		PID_DCAC_Id.Result_min = -2099;
		PID_DCAC_Id.Result_max = 2099;

		PID_DCAC_Iq.Kp = 1.2;
		PID_DCAC_Iq.Ki = 0.05;
		PID_DCAC_Iq.Kd = 0;
		PID_DCAC_Iq.Result_min = -2099;
		PID_DCAC_Iq.Result_max = 2099;
		
		PID_ACDC_V.Kp=1;//0.03     
		PID_ACDC_V.Ki=0.2;//0.01     
    PID_ACDC_V.Kd=0.2;//0.01     
		PID_ACDC_V.Result_min=1;
		PID_ACDC_V.Result_max=1300;
		
		PID_DCDC_V.Kp=30;     
		PID_DCDC_V.Ki=3;     
    PID_DCDC_V.Kd=0;     
		PID_DCDC_V.Result_min=50;
		PID_DCDC_V.Result_max=4150;
		
		
		PID_DCDC_I.Kp=500;    
		PID_DCDC_I.Ki=50;     
    PID_DCDC_I.Kd=0;     
		PID_DCDC_I.Result_min=50;
		PID_DCDC_I.Result_max=4150;
   
		
		
  }


/*************************************************************************
函数功能：增量PID控制器
入口参数:PID名称，测量值，目标值
返回  值：计算结果
根据增量式离散PID公式 
dac+=Kp[e（k）-e(k-1)]+Ki*e(k)+Kd[e(k)-2e(k-1)+e(k-2)]
e(k)代表本次偏差 
e(k-1)代表上一次的偏差  以此类推 
Result代表增量输出
Dac+=Kp[e（k）-e(k-1)]+Ki*e(k)
**************************************************************************/
float Incremental_PID(PID_TypeDef *PID,float Measured,float Target)
{	
	 PID->Bias = Target - Measured;                                                          //计算偏差
	 PID->Result += PID->Kp * (PID->Bias - PID->Now_bias)
	 + PID->Ki * PID->Bias + PID->Kd * (PID->Bias - 2 * PID->Now_bias + PID->Previous_bias);  //增量式PID控制器
	 PID->Previous_bias=PID->Now_bias;                                                       //保存上次偏差
	 PID->Now_bias=PID->Bias;	                                                               //保存本次偏差 
	 if( PID->Result> PID->Result_max)       PID->Result= PID->Result_max;                   //输出限幅
	 else if( PID->Result< PID->Result_min)  PID->Result = PID->Result_min;
	 return PID->Result;  	
}


