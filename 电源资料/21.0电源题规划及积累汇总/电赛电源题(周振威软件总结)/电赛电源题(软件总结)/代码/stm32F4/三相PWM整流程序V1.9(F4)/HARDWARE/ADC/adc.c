#include "adc.h"
#include "delay.h"

#define ADC_SAMPLE_PNUM   6 //ADC采样点数
#define ADC_SAMPLE_CNUM   12 //ADC采样通道数
vu16 AD_Value[ADC_SAMPLE_PNUM][ADC_SAMPLE_CNUM];
vu16  After_filter[ADC_SAMPLE_CNUM];  //用来存放平均值之后的结果



//初始化ADC															   
void  Adc_Init(void)
{
	GPIO_InitTypeDef       GPIO_InitStructure;
	ADC_CommonInitTypeDef  ADC_CommonInitStructure;
	ADC_InitTypeDef        ADC_InitStructure;
	DMA_InitTypeDef        DMA_InitStructure;

	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);//使能GPIOA时钟
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC, ENABLE);//使能GPIOC时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1, ENABLE); //使能ADC1时钟

	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA2, ENABLE);//DMA2时钟使能
	while (DMA_GetCmdStatus(DMA2_Stream0) != DISABLE);//等待DMA可配置

	DMA_InitStructure.DMA_Channel = DMA_Channel_0;//DMA通道，对应ADC1
	DMA_InitStructure.DMA_PeripheralBaseAddr = (uint32_t)ADC1_BASE + 0x4C;//DMA外设地址
	DMA_InitStructure.DMA_Memory0BaseAddr = (uint32_t)AD_Value;//存储器地址
	DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralToMemory;//数据方向外设带存储器
	DMA_InitStructure.DMA_BufferSize = ADC_SAMPLE_PNUM * ADC_SAMPLE_CNUM;//开辟dma空间
	DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;//DMA外设地址固定
	DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;//存储器地址向上生长
	DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_HalfWord;//外设数据半字模式(ADC数据12位)
	DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_HalfWord;//存储器半字模式
	DMA_InitStructure.DMA_Priority = DMA_Priority_High;//优先级高
	DMA_InitStructure.DMA_Mode = DMA_Mode_Circular;//循环转换模式
	DMA_InitStructure.DMA_FIFOMode = DMA_FIFOMode_Disable;//禁止FIFO
	DMA_InitStructure.DMA_FIFOThreshold = DMA_FIFOThreshold_HalfFull;//FIFO的值
	DMA_InitStructure.DMA_MemoryBurst = DMA_MemoryBurst_Single;//单次传输
	DMA_InitStructure.DMA_PeripheralBurst = DMA_PeripheralBurst_Single;//单次传输
	DMA_Init(DMA2_Stream0, &DMA_InitStructure);//初始化

	//先初始化ADC1通道 PA口
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1 | GPIO_Pin_2 | GPIO_Pin_3 | GPIO_Pin_4 | GPIO_Pin_5 | GPIO_Pin_6;
	//GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0|GPIO_Pin_1|GPIO_Pin_2|GPIO_Pin_3;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;//模拟输入
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;//不带上下拉
	GPIO_Init(GPIOA, &GPIO_InitStructure);//初始化

	  //先初始化ADC1通道 PC口
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1 | GPIO_Pin_2 | GPIO_Pin_3 | GPIO_Pin_3;
	//GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0|GPIO_Pin_1;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;//模拟输入
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;//不带上下拉
	GPIO_Init(GPIOC, &GPIO_InitStructure);//初始化

	RCC_APB2PeriphResetCmd(RCC_APB2Periph_ADC1, ENABLE);	  //ADC1复位
	delay_ms(2);
	RCC_APB2PeriphResetCmd(RCC_APB2Periph_ADC1, DISABLE);	//复位结束

	/*通用控制寄存器的配置*/
	ADC_CommonInitStructure.ADC_Mode = ADC_Mode_Independent;//独立模式
	ADC_CommonInitStructure.ADC_TwoSamplingDelay = ADC_TwoSamplingDelay_5Cycles;//两个采样阶段之间的延迟5个时钟
	ADC_CommonInitStructure.ADC_DMAAccessMode = ADC_DMAAccessMode_Disabled; //DMA失能
	ADC_CommonInitStructure.ADC_Prescaler = ADC_Prescaler_Div4;//预分频4分频。ADCCLK=PCLK2/4=84/4=21Mhz,ADC时钟最好不要超过36Mhz
	ADC_CommonInit(&ADC_CommonInitStructure);//初始化

	  /*初始化ADC1*/
	ADC_InitStructure.ADC_Resolution = ADC_Resolution_12b;//12位模式
	ADC_InitStructure.ADC_ScanConvMode = ENABLE;//扫描模式-单通道模式
	ADC_InitStructure.ADC_ContinuousConvMode = ENABLE;//连续转换-单次转换模式
	ADC_InitStructure.ADC_ExternalTrigConvEdge = ADC_ExternalTrigConvEdge_None;//禁止触发检测，使用软件触发
	ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;//右对齐	
	ADC_InitStructure.ADC_NbrOfConversion = ADC_SAMPLE_CNUM;//顺序进行规则转换的ADC通道的数目
	ADC_Init(ADC1, &ADC_InitStructure);//ADC初始化

	ADC_DMARequestAfterLastTransferCmd(ADC1, ENABLE);
	ADC_DMACmd(ADC1, ENABLE);//启用DMA传输
	ADC_Cmd(ADC1, ENABLE);//开启AD转换器

	DMA_Cmd(DMA2_Stream0, ENABLE);//开启DMA传输
	// 配置ADC 通道的转换顺序和采样时间
	ADC_RegularChannelConfig(ADC1, ADC_Channel_0, 1, ADC_SampleTime_28Cycles);	//配置采样时间
	ADC_RegularChannelConfig(ADC1, ADC_Channel_1, 2, ADC_SampleTime_28Cycles);	//配置采样时间
	ADC_RegularChannelConfig(ADC1, ADC_Channel_2, 3, ADC_SampleTime_28Cycles);	//配置采样时间
	ADC_RegularChannelConfig(ADC1, ADC_Channel_3, 4, ADC_SampleTime_28Cycles);	//配置采样时间
	ADC_RegularChannelConfig(ADC1, ADC_Channel_4, 5, ADC_SampleTime_28Cycles);	//配置采样时间
	ADC_RegularChannelConfig(ADC1, ADC_Channel_5, 6, ADC_SampleTime_28Cycles);	//配置采样时间
	ADC_RegularChannelConfig(ADC1, ADC_Channel_6, 7, ADC_SampleTime_28Cycles);	//配置采样时间

	ADC_RegularChannelConfig(ADC1, ADC_Channel_10, 8, ADC_SampleTime_28Cycles);	//配置采样时间
	ADC_RegularChannelConfig(ADC1, ADC_Channel_11, 9, ADC_SampleTime_28Cycles);	//配置采样时间
	ADC_RegularChannelConfig(ADC1, ADC_Channel_12, 10, ADC_SampleTime_28Cycles);	//配置采样时间
	ADC_RegularChannelConfig(ADC1, ADC_Channel_13, 11, ADC_SampleTime_28Cycles);	//配置采样时间
	ADC_RegularChannelConfig(ADC1, ADC_Channel_14, 12, ADC_SampleTime_28Cycles);	//配置采样时间

	ADC_SoftwareStartConv(ADC1);//启动软件转换

}


//读取通道电压值
int ADC_Value(u8 Channel)	 //Channel选择ADC通道
{
	unsigned int sum = 0, temp;
	u8  number;
	for (number = 0; number < ADC_SAMPLE_PNUM; number++)	   	            //每通道采N次		
	{
		temp = AD_Value[number][Channel];
		sum += temp;			//通道Channel	  	
	}
	After_filter[Channel] = sum / ADC_SAMPLE_PNUM;
	sum = 0;
	return After_filter[Channel];
}


/*******************************************************************************************
*函数名称:int filter(u8 Channel)    //中位值平均滤波法（又称防脉冲干扰平均滤波法）
*入口参数:u8 Channel                //选择ADC通道
*返回值:  (sum/(N-2))               //滤波后结果
*函数功能:相当于“中位值滤波法”+“算术平均滤波法”
*函数说明:连续采样 N 个数据，去掉一个最大值和一个最小值
*         然后计算 N-2 个数据的算术平均值
*         N 值的选取：3~14
*******************************************************************************************/
u16 ADC_Filter(u8 Channel)		//中位值平均滤波法（又称防脉冲干扰平均滤波法）
{
	u8 count, i, j;
	u32 sum = 0;
	u16 temp = 0;
	u16 tempbuf[ADC_SAMPLE_PNUM];
	for (i = 0; i < ADC_SAMPLE_PNUM; i++)
	{
		tempbuf[i] = AD_Value[i][Channel];
	}
	for (j = 0; j < ADC_SAMPLE_PNUM; j++)     //冒泡法
	{
		for (i = j; i < ADC_SAMPLE_PNUM; i++)
		{
			if (tempbuf[i] > tempbuf[j])
			{
				temp = tempbuf[i];
				tempbuf[i] = tempbuf[j];
				tempbuf[j] = temp;
			}
		}
	}
	for (count = 1; count < ADC_SAMPLE_PNUM - 1; count++)
		sum = sum + tempbuf[count];
	return (sum / (ADC_SAMPLE_PNUM - 2));
}


/*****************************************************************************
*函数名称:int Rms_voltage( int *arr,int data_len )
*入口参数:int *arr               //输入数据指针
*         int data_len           //数据长度
*返回值:  rms                    //均方根值
*函数功能:取均方根值
*****************************************************************************/
int Rms_voltage(int* arr, int data_len)
{
	static int sum = 0, rms = 0;
	int i;
	for (i = 0; i < data_len; i++)
	{
		sum += arr[i] * arr[i];         //计算平方和
	}
	rms = sqrt(sum / data_len);  //平方和取平均，再开方
	sum = 0;
	return rms;
}



/*************************************************************************************************************
*函数名称:u16 First_order_filter(u8 Channel,u8 coefficient)   //一阶低通滤波器（又称一阶惯性滤波器）
*入口参数:u8 Channel                                    //选择ADC通道
*         u8 coefficien                                //滤波器滤波系数   取值0--100
*返回值:  filtered_data                                //滤波后结果
*函数功能:一阶低通滤波
*函数说明:Y(n)=aX(n)+(1-a)Y(n-1)
*				 X(n)为本次采样值
*				 Y(n-1)为上次滤波输出值
*				 Y(n)为本次滤波输出值
*        一阶低通滤波器采用本次采样值与上次滤波输出值进行加权，得到有效滤波值，使得输出对输入有反馈作用
*************************************************************************************************************/
u16 First_order_filter(u8 Channel, u8 coefficient)    //一阶低通滤波器（又称一阶惯性滤波器）
{
	static u16 filtered_data[ADC_SAMPLE_CNUM], data_collection[ADC_SAMPLE_CNUM];

	data_collection[Channel] = ADC_Filter(Channel);            //获取ADC采集值      
	if (data_collection[Channel] < filtered_data[Channel])
	{
		filtered_data[Channel] = filtered_data[Channel] - (filtered_data[Channel] - data_collection[Channel]) * coefficient / 100;
	}
	else
	{
		filtered_data[Channel] = filtered_data[Channel] + (data_collection[Channel] - filtered_data[Channel]) * coefficient / 100;
	}
	return filtered_data[Channel];
}






/*************************************************************************************************************
*函数名称:void Second_order_Filter_Init(Second_order_Filter *Biquad_filter,u16 frequency,u16 sampleRate,float Q,u8 type)    //二阶低通滤波参数初始化
*入口参数:Second_order_Filter    参数指针地址
*        u16 frequency           中心点频率（截至频率）
*        u16 sampleRate          采样频率
*        float Q                 品质因数
*        u8 type                 通带类型选择
*函数功能:二阶低通滤波参数初始化
*************************************************************************************************************/

Second_order_Filter Sin;
Second_order_Filter Cos;
Second_order_Filter AC_DC_V;
Second_order_Filter DC_DC_V;
Second_order_Filter DC_DC_I;
void Second_order_Filter_Init(Second_order_Filter* Biquad_filter, u16 frequency, u16 sampleRate, float Q, u8 type)    //二阶低通滤波参数初始化
{
	Biquad_filter->wc = 2 * PI * frequency / sampleRate;
	Biquad_filter->alpha = arm_sin_f32(Biquad_filter->wc) / (2 * Q);
	switch (type)
	{
	case BIQUAD_LOWPASS:    //低通滤波器参数

		Biquad_filter->b0 = (1 - arm_cos_f32(Biquad_filter->wc)) / 2;
		Biquad_filter->b1 = Biquad_filter->b0 * 2;
		Biquad_filter->b2 = Biquad_filter->b0;
		Biquad_filter->a0 = 1 + Biquad_filter->alpha;
		Biquad_filter->a1 = -2 * arm_cos_f32(Biquad_filter->wc);
		Biquad_filter->a2 = 1 - Biquad_filter->alpha;
		break;

	case BIQUAD_HIGHPASS:    //高通滤波器参数

		Biquad_filter->b0 = (1 + arm_cos_f32(Biquad_filter->wc)) / 2;
		Biquad_filter->b1 = -Biquad_filter->b0 * 2;
		Biquad_filter->b2 = Biquad_filter->b0;
		Biquad_filter->a0 = 1 + Biquad_filter->alpha;
		Biquad_filter->a1 = -2 * arm_cos_f32(Biquad_filter->wc);
		Biquad_filter->a2 = 1 - Biquad_filter->alpha;
		break;

	case BIQUAD_BANDPASS_PEAK: //带通滤波器参数

		Biquad_filter->b0 = Biquad_filter->alpha * Q;
		Biquad_filter->b1 = 0;
		Biquad_filter->b2 = -Biquad_filter->alpha * Q;
		Biquad_filter->a0 = 1 + Biquad_filter->alpha;
		Biquad_filter->a1 = -2 * arm_cos_f32(Biquad_filter->wc);
		Biquad_filter->a2 = 1 - Biquad_filter->alpha;
		break;
	}

	Biquad_filter->b0 = Biquad_filter->b0 / Biquad_filter->a0;
	Biquad_filter->b1 = Biquad_filter->b1 / Biquad_filter->a0;
	Biquad_filter->b2 = Biquad_filter->b2 / Biquad_filter->a0;
	Biquad_filter->a1 = Biquad_filter->a1 / Biquad_filter->a0;
	Biquad_filter->a2 = Biquad_filter->a2 / Biquad_filter->a0;


}
/*************************************************************************************************************
*函数名称:u16 Second_order_filter(Second_order_Filter *Biquad_filter,u8 Channel)   // 二阶低通滤波器
*入口参数:Second_order_Filter  //参数指针地址
*        ADC_Value            //输入电压
*函数功能:二阶低通滤波
*函数说明:Y(n)=[b0X(n)+2b0X(n-1)+b0X(n-2)-a1Y(n-1)-a2Y(n-2)]/a0
*				 X(n)为本次采样值
*				 X(n-1)为上一采样值
*				 X(n-2)为上两采样值 
*				 Y(n)为本次滤波输出值
*				 Y(n-1)为上一次滤波输出值
*				 Y(n-2)为上两次滤波输出值
*************************************************************************************************************/

float Second_order_filter(Second_order_Filter* Biquad_filter, int ADC_Value)   // 二阶低通滤波器
{
	Biquad_filter->Input = ADC_Value;	    //获取ADC采集值
	Biquad_filter->Output = Biquad_filter->b0 * Biquad_filter->Input + Biquad_filter->b1
		* Biquad_filter->Last_IN + Biquad_filter->b2 * Biquad_filter->Last_two_IN - Biquad_filter->a1
		* Biquad_filter->Last_OUT - Biquad_filter->a2 * Biquad_filter->Last_two_OUT;
	//储存滤波结果
	Biquad_filter->Last_two_OUT = Biquad_filter->Last_OUT;
	Biquad_filter->Last_OUT = Biquad_filter->Output;
	Biquad_filter->Last_two_IN = Biquad_filter->Last_IN;
	Biquad_filter->Last_IN = Biquad_filter->Input;
	return Biquad_filter->Output;      //输出滤波结果
}
