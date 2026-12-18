#ifndef __ADC_H
#define __ADC_H
#include "sys.h"
#include "arm_math.h"

typedef enum   //此枚举是用来定义ADC通道名称的，每次在使用时事先对此通道进行命名赋值
 {
	 PLL_A,
	 PLL_B,
	 PLL_C,
	 IA,
	 IB,
	 IC,
	 ACDC_V,
	 DCDC_V,
	 DCDC_I,
	}ADC_Channel_names;
 
typedef enum 
{
    BIQUAD_LOWPASS,       //低通滤波
    BIQUAD_HIGHPASS,      //高通滤波
    BIQUAD_BANDPASS_PEAK, //带通滤波
} sample_t;               //此枚举用于定义二阶滤波器的类型



typedef struct     //PID初始化参数，每次一个PID都要重新定义一个新名称。
{
  float wc;
	float alpha;
	float b0;
	float b1;
	float b2;
	float	a0;
	float a1;
	float a2;
	float Input;          //输入
	float Last_IN;        //上一次输入
	float Last_two_IN;    //上两次输入
	float	Output;         //输出
	float Last_OUT;       //上一次输出
	float Last_two_OUT;		//上两次输出
	
} Second_order_Filter;

extern Second_order_Filter Sin;
extern Second_order_Filter Cos;
extern Second_order_Filter AC_DC_V;
extern Second_order_Filter DC_DC_V;
extern Second_order_Filter DC_DC_I;

void Adc_Init(void); 				//ADC通道初始化

int ADC_Value(u8 Channel);	
u16 ADC_Filter(u8 Channel);		//中位值平均滤波法（又称防脉冲干扰平均滤波法）
int Rms_voltage( int *arr,int data_len );
u16 First_order_filter(u8 Channel,u8 coefficient);   //一阶低通滤波器
void Second_order_Filter_Init(Second_order_Filter *Biquad_filter,u16 frequency,u16 sampleRate,float Q,u8 type);     //二阶低通滤波参数初始化
float Second_order_filter(Second_order_Filter *Biquad_filter,int ADC_Value) ;   // 二阶低通滤波器



#endif


