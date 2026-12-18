#include "stm32f10x.h"
#include "Delay.h"
#include "sys.h"
#include "usart.h"
#include "lcd.h"
#include "ADC.h"
#include "DMA.h"
#include "TIMER.h"
#include "table_fft.h"
#include "stm32_dsp.h"
#include "math.h"
#include "Key.h"
#include "BEEP.h"
#include "DAC.h"
#include "EXTI.h"
#include "LED.h"

#define NPT 1024								//采样点数
#define PI2 6.28318530717959


//主函数之后的函数
void lcd_huadian(u16 a,u16 b,u16 color);//画点函数
void lcd_huaxian(u16 x1,u16 y1,u16 x2,u16 y2);//画线函数
void window(void);//主界面
void clear_point(u16 mode);//更新显示屏当前列
void GetPowerMag(void);//FFT变换，输出频率

int long fftin [NPT];//FFT输入
int long fftout[NPT];//FFT输出
u32 FFT_Mag[NPT/2]={0};//幅频特性
u16 magout[NPT];//模拟正弦波输出缓存区



u16 table[15] ={16,32,48,64,80,96,112,128,144,160,176,192,208,224,240};//标点横坐标
u16 currentadc;//实时采样数据
u16 adcx[NPT];//adc数值缓存
double adcy[NPT];
u32 adcmax;//采样最大值和最小值
u32 adcmin;
u8 adc_flag=0;//采样结束标志

u8 key_flag=0;//按键扫描标志
u8 show_flag=1;//更新暂停标志
u16 T=300;//定时器2重载值，不能小于PWM的Pluse值
u16 T2=39;
u16 pre=1;//定时器2预分频值
long fre;//采样频率 kHz
long F;//波形频率
u16 temp=0;//幅值最大的频率成分
u16 t=0;
u16 key;//按键值
float A=1;
u32 a=0;
u16 pl=1;
u16 pll=1;
u32 High=0;
u32 Low=0;
u32 flag=5;
u8 flagg=0;
u8 worinima=1;
u8 keyy=0;
u8 VPPP=2.0;
u16 skk;

void reset_all()//改变波形后传参
{
	setDDS(VPPP,freq_dac,50,dac_keep);
	DAC1_BUFF_Reload();
	dacInit();
	DAC1_DMA1_Init();
	TIM_Cmd(TIM4,ENABLE);
	
	
}

int main(void)
{
	u16 i;
	
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);//配置中断控制器优先级分组	优先级分组设为2 四个抢占优先级和四个子优先级
	MYDMA1_Config(DMA1_Channel1,(u32)&ADC1->DR,(u32)&currentadc,1);//初始化DMA1通道1		ADC寄存器搬运到缓存变量，最后参数为1代表只搬运一个数据
	uart_init(115200);//初始化配置串口的波特率
	LED_Init();//初始化LED
	MYEXTI_Init();//初始化EXTI
	LCD_Init();
	MYADC_Init();
	BEEP_Init();

	
	TIM2_PWM_Init(T-1,pre-1,T/2);	//最大频率72000000/1/2000=3.6KHz			TIM2PWM驱动DAC采集
	TIM1_Init();//输入捕获测占空比

	LCD_Clear(BLACK);
	window();
	
	fre=72000000/T/pre;//更新采样频率		定时器2触发adc采样，系统时钟除以预分频和自动重装
	
	
	//ADC由TIM2触发，所以实际上对TIM2初始化就会触发ADC
	while(1)
	{
			
				reset_all();
			
//			skk=ADC_Waveform_Get(adcx,NPT,adcy,NPT);
		if(flag%3==2)//状态机程序 总共三个状态
		{
			//设置采样频率
			T=300;
			fre=240000;
			TIM2_PWM_Init(T-1,pre-1,T/2);	//最大频率72000000/1/2000=3.6KHz
			
			LED0=!LED0;//我不理解
			DMA_Cmd(DMA1_Channel1,ENABLE);//使能DMA1的通道1，为ADC采集的数据搬运
			delay_ms(100);
			
			//当标志位为1时采样结束跳出循环，标志位在DMA的中断程序中被置1
			while(adc_flag==0)//DMA搬运完成之后给标志位置一
			{
			LED1=!LED1;
			delay_ms(100);//等待采样完成
			}
			adc_flag=0;//重置标志位
			
			
			
			if(show_flag==1)
			{
				clear_point(1);    //更新显示屏当前列，采用连线绘制
			}
			
			flag++;
		}
		else if(flag%3==0)
		{
			
			TIM2_PWM_Init(T-1,pre-1,T/2);		
			LED0=!LED0;
			DMA_Cmd(DMA1_Channel1,ENABLE);
			delay_ms(100);
			
			while(adc_flag==0)
			{
				LED1=!LED1;
				delay_ms(100);//等待采样完成
			}
			adc_flag=0;
			
			for(i=0;i<NPT;i++)//遍历采样次数
			{
				//DMA1的中断函数中把采集数据从缓存变量赋值给数组
				fftin[i]=0;
				fftin[i]=adcx[i]<<16;//左移16位之后，把ADC采样的缓存数据，赋值给FFT输入的数组
			}
			POINT_COLOR=BLUE;
			GetPowerMag();//计算各次谐波幅值
			
			flag++;
		}
		else if(flag%3==1)
		{
			//初始化定时器初始化DMA
			TIM2_PWM_Init(T-1,pre-1,T/2);		
			LED0=!LED0;
			DMA_Cmd(DMA1_Channel1,ENABLE);
			delay_ms(100);
			
			while(adc_flag==0)
			{
				LED1=!LED1;
				delay_ms(100);
			}
			adc_flag=0;
			
			
			for(i=0;i<NPT;i++)//ADC数组赋值给FFT数组，找出ADC数组的最大最小值
			{
				fftin[i]=0;
				fftin[i]=adcx[i]<<16;
			
				//找到ADC采样点的最大值和最小值
				if(adcx[i] >= adcmax)
				{			
					adcmax = adcx[i];
				}			
				if(adcx[i] <= adcmin)
				{			
					adcmin = adcx[i];
				}		
			}
			
		
			
			
			
			POINT_COLOR=WHITE;
			GetPowerMag();//计算谐波幅值
			LCD_ShowNum(720,380,fre,6,16);//更新采样率显示
	    LCD_ShowNum(720,315,F,6,16);
			
			adcmax=adcmax*0.8;   //0.8 ≈ 3300/4096	放缩
			adcmin=adcmin*0.8;
			
			LCD_ShowNum(730,25,adcmax-10,4,16);	//显示最大值
			LCD_ShowNum(730,95,adcmin,4,16);	//显示最小值
			LCD_ShowNum(730,165,adcmax-adcmin-10,4,16);	//显示幅值
			LCD_ShowNum(720,235,IC_GetDuty(),6,16);
		
			flag++;
		}
	}
}





//画点函数，反转y坐标
void lcd_huadian(u16 a,u16 b,u16 color)
{
	LCD_Fast_DrawPoint(a,b,color);//在坐标为(a,b)的地方画上颜色为color的点
}

//画线函数，反转Y坐标
void lcd_huaxian(u16 x1,u16 y1,u16 x2,u16 y2)
{
	LCD_DrawLine(x1,y1,x2,y2);
}

//主界面设置
void window(void)
{
	u16 x,i;
	static u16 h;
	
	POINT_COLOR=YELLOW;
	
	LCD_ShowString(740,5,200,16,16,"max:");
	LCD_ShowString(770,25,200,16,16,"mv");
	LCD_ShowString(740,75,200,16,16,"min:");
	LCD_ShowString(770,95,200,16,16,"mv");
	LCD_ShowString(740,145,200,16,16,"vpp:");
	LCD_ShowString(770,165,200,16,16,"mv");
	LCD_ShowString(740,215,200,16,16,"Duty:");
	LCD_ShowString(770,235,200,16,16,"%");
	LCD_ShowString(740,295,200,16,16,"F:");
	LCD_ShowString(770,315,200,16,16,"HZ");
	LCD_ShowString(740,360,200,16,16,"OSR:");  //采样率	
	LCD_ShowString(770,380,200,16,16,"Hz");
	
	POINT_COLOR=WHITE;			
	lcd_huaxian(20,20,20,460);//左边竖线
	lcd_huaxian(680,20,680,460);//右边竖线
	lcd_huaxian(16,20,680,20);		
	lcd_huaxian(16,460,680,460);

	for(x=16;x<680;x++)
	{
		lcd_huadian(x,240,WHITE);
		if(x==358) 
		{
			lcd_huaxian(x,21,x,459);
		}
	}
	
}



void clear_point(u16 mode)
{
	u16 x,y,i,past_vol,pre_vol,fudu=16,cnt=1;
	static u16 h; 
	
	POINT_COLOR=BLUE;

	for(x=20,y=20;x<680;x++)//数据刷新从16-700，X轴
	{	
			if(worinima==0)
				pl=660/ADC_Waveform_Get(adcx,NPT,adcy,NPT);
			else if(worinima==1)
				pl=pll;
			POINT_COLOR=BLACK;	//按列清除
			if(x!=358)	//y轴不进行列清除
			{
				lcd_huaxian(x,39,x,439);//清除坐标X列上的波形
			}
			//绘制坐标
			POINT_COLOR=WHITE;
			lcd_huaxian(20,40,20,440);//在X为16的列上40-440点画线
			lcd_huadian(x,240,WHITE);//数据刷新过程，把中间X坐标清除的点画上
			if(x==358) //画纵轴上的刻度
			{
				lcd_huaxian(x,40,x,440);
			}
			if(worinima==1)
				pre_vol = adcx[fudu]/4096.0*199;
			else if(worinima==0)
			{
				adcmax=0;
				adcmin=0;
					for(i=StartX;i<EndX;i++)//ADC数组赋值给FFT数组，找出ADC数组的最大最小值
				{	
					//找到ADC采样点的最大值和最小值
					if(adcx[i] >= adcmax)
					{			
						adcmax = adcx[i];
					}			
					if(adcx[i] <= adcmin)
					{			
						adcmin = adcx[i];
					}		
				}
				if(adcmax>10)
				pre_vol = adcx[fudu]/(adcmax*1.0)*169;//取ADC采样的数组，从fudu=16开始，取出数组中的数据。进行放缩	
			}
			
			
			if(y<x-10)
		   {		           
				//波形更新
				if(mode==1)
				{
					POINT_COLOR=YELLOW;
					if(x>20&&x<680&&x!=358)	//去除第一个，最后一个以及y轴上点的绘制
						lcd_huaxian(y,240-A*past_vol,y+pl,240-A*pre_vol);//由X轴的前一个点，向X轴的后一个点连线，纵坐标由上一个转化的值指向下一个转换的值
				}
				else
					lcd_huadian(x,440-pre_vol,YELLOW);
                
				past_vol = pre_vol;
					fudu++;
				
				
				y=y+pl;//adc缓存数组和横坐标递增
			}
			
}
}







//计算各谐波幅值  先把数组分解出实部和虚部，然后平方和就是幅值
void GetPowerMag(void)
{
	float X,Y,Mag,magmax;//实部，虚部，各频率幅值，最大幅值
	u16 i;
	
	//调用函数对fftin数组进行FFT变换，结果存储在fftout数组当中
	cr4_fft_1024_stm32(fftout, fftin, NPT);
	
	for(i=1; i<NPT/2; i++)//遍历频域信号一半的长度
  {
			//在fftout数组中读取实部和虚部
		X = (fftout[i] << 16) >> 16;	//低16位存实部
		Y = (fftout[i] >> 16);			//高16位存虚部
		
		Mag = sqrt(X * X + Y * Y); 		//计算模值对应波形时刻纵轴上的值	并储存
		FFT_Mag[i]=Mag;					//存入缓存，用于输出查验
			
		//获取最大频率分量及其幅值
		if(Mag > magmax)//保存最大的模值，也就是波形中的峰值
		{
			magmax = Mag;
			temp = i;//保存最大模值在数组中位置
		}
  }
	
	F=(u32)(temp*(fre*1.0/NPT));
	
	if(F>500)
		fre=PI2*F/2;
	else
		fre=1567;//2pi*500/2

	
	T=72000000/fre/pre;//系统时钟除以采样频率除以预分频等于自动重装
	
	TIM2_PWM_Init(T-1,pre-1,T/2);	
	
}



//DMA中断用于完整采样一次，将其存储在adc数组中，用于数据处理
void DMA1_Channel1_IRQHandler(void)//DMA传输数据完成时进入中断
{
	//中断函数中都是if函数检查标志位，然后结束时清除标志位
	if(DMA_GetITStatus(DMA1_IT_TC1)!=RESET)//如果DMA1的通道1的传输完成中断状态为SET，则执行语句
	{
		adcx[t]=currentadc;//当前采样数据，保存到数组中
		t++;
		//每次进中断搬运一个数组元素的数据
		if(t==NPT)//重置和立标志置位
		{
			t=0;
			adc_flag=1;//置标志位，用于判断采样完成
			DMA_Cmd(DMA1_Channel1, DISABLE);        //失能DMA
		}
	}
	DMA_ClearITPendingBit(DMA1_IT_TC1);//清除中断标志位
}


///三个外部中断用于按键读取
static uint8_t lzj=1;
void EXTI0_IRQHandler(void)//改成缩小幅度
{
	lzj++;
	delay_ms(20);//消抖
	u8 cao;
	cao=worinima;
	if(WK_UP==1)	 	 //WK_UP按键
	{	
		BEEP=1;
		delay_ms(50);
		BEEP=0;
		lzj=lzj%2;
		
		if(lzj==1)
		{
	
			worinima=1;
		}
		else if(lzj==0)
		{

			worinima=0;
		}
		pl=660/skk;
		if(worinima==cao)
		{
			worinima=1-cao;
		}
	}
	EXTI_ClearITPendingBit(EXTI_Line0); //清除LINE0上的中断标志位  
}

void EXTI3_IRQHandler(void)
{
	delay_ms(10);//消抖
	if(KEY1==0)	 //按键KEY1
	{	
		BEEP=1;
		delay_ms(50);
		BEEP=0;
		pll=pll+2;
		if(pll>10)
		{
			pll=1;
		}
		flagg=0;
		//TIM_PrescalerConfig(TIM3,T2-1,TIM_PSCReloadMode_Immediate);
	}		 
	EXTI_ClearITPendingBit(EXTI_Line3);  //清除LINE3上的中断标志位  
}

void EXTI4_IRQHandler(void)//改成函数信号发生器调节
{
	delay_ms(10);//消抖
	if(KEY0==0)	 //按键KEY0
	{
		BEEP=1;
		delay_ms(50);
		BEEP=0;
		flagg=1;
		dac_keep++;
		if(dac_keep>4)
			dac_keep=1;
	}		 
	EXTI_ClearITPendingBit(EXTI_Line4);  //清除LINE4上的中断标志位  
}

//void EXTI15_10_IRQHandler(void)//改成函数信号发生器调节
//{
//	if(EXTI_GetITStatus(EXTI_Line10)==SET)
//	{
//			delay_ms(10);//消抖
//		if(KEY10==0)	 //按键KEY0
//		{
//			 BEEP=1;
//			delay_ms(50);
//			BEEP=0;	
//		}	
//		freq_dac-=100;
//		EXTI_ClearITPendingBit(EXTI_Line10);  //清除LINE4上的中断标志位  
//	}
//		
//	if(EXTI_GetITStatus(EXTI_Line15)==SET)
//	{
//			delay_ms(10);//消抖
//		if(KEY15==0)	 //按键KEY0
//		{
//			 BEEP=1;
//			delay_ms(50);
//			BEEP=0;	
//		}	
//		freq_dac-=500;
//		EXTI_ClearITPendingBit(EXTI_Line15);  //清除LINE4上的中断标志位  
//	}
//	
//	if(EXTI_GetITStatus(EXTI_Line13)==SET)
//	{
//			delay_ms(10);//消抖
//		if(KEY13==0)	 //按键KEY0
//		{
//			 BEEP=1;
//			delay_ms(50);
//			BEEP=0;	
//		}	
//		freq_dac+=500;
//		EXTI_ClearITPendingBit(EXTI_Line13);  //清除LINE4上的中断标志位  
//	}
//	
//	if(EXTI_GetITStatus(EXTI_Line12)==SET)
//	{
//			delay_ms(10);//消抖
//		if(KEY12==0)	 //按键KEY0
//		{
//			 BEEP=1;
//			delay_ms(50);
//			BEEP=0;	
//		}	
//		freq_dac+=100;
//		EXTI_ClearITPendingBit(EXTI_Line12);  //清除LINE4上的中断标志位  
//	}
//}


