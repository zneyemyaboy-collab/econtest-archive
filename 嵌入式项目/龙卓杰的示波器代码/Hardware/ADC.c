#include "stm32f10x.h"
#include "lcd.h"
void MYADC_Init()
{
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1,ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA,ENABLE);
	RCC_ADCCLKConfig(RCC_PCLK2_Div6);//将APB2时钟总线进行6分频，也就是16mhz作为adc的时钟频率
	
	ADC_InitTypeDef ADCInitStructure;
	GPIO_InitTypeDef GPIOInitStructure;
	
	GPIOInitStructure.GPIO_Mode=GPIO_Mode_AIN;
	GPIOInitStructure.GPIO_Pin=GPIO_Pin_6;
	GPIOInitStructure.GPIO_Speed=GPIO_Speed_50MHz;
	GPIO_Init(GPIOA,&GPIOInitStructure);
	
	ADC_DeInit(ADC1);//复位ADC1，所有的寄存器全部恢复成缺省配置
	ADCInitStructure.ADC_ContinuousConvMode=DISABLE;//非连续转换
	ADCInitStructure.ADC_DataAlign=ADC_DataAlign_Right;//选择ADC的数据右对齐
	ADCInitStructure.ADC_ExternalTrigConv=ADC_ExternalTrigConv_T2_CC2;//选择定时器2触发ADC1
	ADCInitStructure.ADC_Mode=ADC_Mode_Independent;//ADC1工作在独立模式
	ADCInitStructure.ADC_NbrOfChannel=1;//顺序进行规则转换的ADC通道数目
	ADCInitStructure.ADC_ScanConvMode=DISABLE;//不使用扫描转换模式，不连续转换多个通道的模拟信号输入
	ADC_Init(ADC1,&ADCInitStructure);
	
	ADC_Cmd(ADC1,ENABLE);//使能
	
	ADC_DMACmd(ADC1,ENABLE);//ADC1的DMA功能使能
	
	ADC_ResetCalibration(ADC1);//重置ADC1的通道校准设置
	
	ADC_RegularChannelConfig(ADC1,ADC_Channel_6,1,ADC_SampleTime_1Cycles5);//使用ADC进行模拟信号转换时需要指定转换通道和相关的采样参数	第一个转换通道，采样时间设置成1.5个时钟周期
	
	ADC_ResetCalibration(ADC1);//复位较准寄存器
	while(ADC_GetResetCalibrationStatus(ADC1));//等待复位校准结束
	
	ADC_StartCalibration(ADC1);//启动ADC1的校准过程，使用ADC进行模拟信号转换之前需要校准保证精确度	
	while(ADC_GetCalibrationStatus(ADC1));//等待ADC校准完成
	
	ADC_ExternalTrigConvCmd(ADC1,ENABLE);//使能ADC1软件触发转换的函数，这样可以使用软件方式进行模拟信号的转换

}



/**----------------------------------------------------------------------------
* @FunctionName  : ADC_Waveform_Get()     	
* @Description   : 波形提取
* @Data          : 2016/8/17	
* @Explain       : None	
-------------------------------------------------------------------------------
SourceBuff :源数据数组
SourceLenth：源数据长度
ResultBuff：输出据数组
ResultLenth：输出数据长度
return:0失败   其他：取样点数
------------------------------------------------------------------------------*/
u16 EndX=0,StartX=0;

u16 ADC_Waveform_Get(u16 *SourceBuff,u16 SourceLenth,double *ResultBuff,u16 ResultLenth)
{
		double ZoomX = 0.0f,SourceX = 0.0f,SourceDecimX = 0.0f;
		u16 i = 0;
		u16 Max = 0,Min = 0xffff,Vpp = 0;   
	 
		/* 取个周期 -------------------------------------*/
		for(i = 0;i< SourceLenth;i++)
		{
				if(SourceBuff[i] > 4096) 
						return 0;              //DMA传输溢出 12位的DMA最大值是4096 			 
				if(Max < SourceBuff[i]) 		//找出ADC采样数组的最大值和最小值
					  Max = SourceBuff[i];
				if(Min > SourceBuff[i]) 
					Min = SourceBuff[i]; 
		}	  
		Vpp = Max - Min; 		//计算峰值
		i = SourceLenth/100;//去掉前面1%的不稳定数据		例如前40个数据不要
		

		for(;i< SourceLenth;i++)
				if(SourceBuff[i] + Min > Vpp - Vpp/10) break;//第一次大于顶点
		for(;i< SourceLenth;i++)
				if(SourceBuff[i] + Min  < Vpp/2) break;//第一次小于百分之五十，找到起始点
		StartX = i; 
		for(;i< SourceLenth;i++)
				if(SourceBuff[i] + Min  > Vpp - Vpp/10) break;//第二次大于百分之九十
		for(;i< SourceLenth;i++)
				if(SourceBuff[i] + Min  < Vpp/2) break;
		for(;i< SourceLenth;i++)
				if(SourceBuff[i] + Min  > Vpp - Vpp/10) break;//第三次大于百分之九十
		for(;i< SourceLenth;i++)
				if(SourceBuff[i] + Min  < Vpp/2) break;//结束点
		EndX = i;		   
		

		
	return EndX - StartX;
}