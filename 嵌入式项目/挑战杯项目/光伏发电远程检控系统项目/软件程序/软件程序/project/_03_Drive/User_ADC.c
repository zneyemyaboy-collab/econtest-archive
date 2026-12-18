/* ****************************
 * Project description:
 *
 * ADC initialization file
 *
 * Author: 创新基地 -> 2019 Mao
 *
 * Creation Date: 2021/10/06 - 1
 * ****************************/
 
 /* ***************************** Include & Define Part     	*****************************/
#include "User_ADC.h"
 
#define BaseVol 3.299
 
uint32_t ADCData[ADCDataLength];
uint8_t ADC_Sign = 0;
/* ***************************** Initialization Part        *****************************
 * 初始化函数区
 * */

// 初始化ADC 参数：模式序号
// 注：所有模式均由TIM3触发采样，即都被配置为单次采样
// mode -> 0 ：独立模式单通道采样
// mode -> 1 ：双通道规则同步采样
void User_ADC_Init(void)
{

		User_ADC_GPIO_Init();
		
		ADC_DualMode_RegSimult_Init();
		
		ADC_DMA_Init();
		
		ADC_DMA_NVIC_Init();
		
		ADC_TIM3_Init( 5000 );	// 初始化采样率为5kHz
}

 
// 采样GPIO口初始化 参数：采样通道数量
void User_ADC_GPIO_Init(void)	
{
	GPIO_InitTypeDef GPIO_InitStruct;
	
	RCC_AHB1PeriphClockCmd( RCC_AHB1Periph_GPIOA , ENABLE );
	
	GPIO_InitStruct.GPIO_Pin = GPIO_Pin_1 | GPIO_Pin_2;
	
	GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AN;
	GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_NOPULL;
	GPIO_InitStruct.GPIO_Speed = GPIO_High_Speed;
	
	GPIO_Init( GPIOA , &GPIO_InitStruct );
}


// 双通道ADC规则采样初始化
void ADC_DualMode_RegSimult_Init()
{
	// Creat ADC InitStruct and ComInitStruct
	ADC_InitTypeDef ADC_InitStruct;
	ADC_CommonInitTypeDef ADC_ComInitStruct;
	
	// Enable the ADC clock
	RCC_APB2PeriphClockCmd( RCC_APB2Periph_ADC1 , ENABLE );
	RCC_APB2PeriphClockCmd( RCC_APB2Periph_ADC2 , ENABLE );
	
	// Configure ADC Common
	ADC_ComInitStruct.ADC_Mode = ADC_DualMode_RegSimult;										// 工作模式 -> 双通道规则同步
	ADC_ComInitStruct.ADC_Prescaler = ADC_Prescaler_Div4;										// 分频系数 -> 四分频
	ADC_ComInitStruct.ADC_DMAAccessMode = ADC_DMAAccessMode_2;							// DMA传输模式 -> 模式2
	ADC_ComInitStruct.ADC_TwoSamplingDelay = ADC_TwoSamplingDelay_5Cycles;	// 采样间隔 -> 五个时钟周期
	
	ADC_CommonInit( &ADC_ComInitStruct );
	
	// Configure ADC
	ADC_InitStruct.ADC_Resolution            = ADC_Resolution_12b;       				// 采样分辨率 -> 12位  
	ADC_InitStruct.ADC_ScanConvMode          = ENABLE;													// 扫描转换 -> 失能
	ADC_InitStruct.ADC_ContinuousConvMode    = DISABLE;													// 连续转换 -> 失能
	ADC_InitStruct.ADC_ExternalTrigConvEdge  = ADC_ExternalTrigConvEdge_Rising; // 外部触发转换边沿 -> 上升沿
	ADC_InitStruct.ADC_ExternalTrigConv      = ADC_ExternalTrigConv_T3_TRGO;		// 外部触发转换 -> TIM3触发
	ADC_InitStruct.ADC_DataAlign             = ADC_DataAlign_Right;							// 数据对齐方式 -> 右对齐
	ADC_InitStruct.ADC_NbrOfConversion       = 1;    														// 转换数量 -> 1个
	
	ADC_Init( ADC1 , &ADC_InitStruct );	
	ADC_Init( ADC2 , &ADC_InitStruct );
	
	// Configure ADC Channel
	ADC_RegularChannelConfig( ADC1 , ADC_Channel_1 , 1 , ADC_SampleTime_15Cycles );
	ADC_RegularChannelConfig( ADC2 , ADC_Channel_2 , 1 , ADC_SampleTime_15Cycles );
	
	ADC_DMARequestAfterLastTransferCmd( ADC1 , ENABLE );
	ADC_DMARequestAfterLastTransferCmd( ADC2 , ENABLE );
	
	// Enable ADC -> DMA
	ADC_DMACmd( ADC1 , ENABLE );
	ADC_DMACmd( ADC2 , ENABLE );
	
	// Enable ADC
	ADC_Cmd( ADC1 , ENABLE );
	ADC_Cmd( ADC2 , ENABLE );
}

// ADC采样传输DMA初始化 参数：1>工作模式
void ADC_DMA_Init( void )	
{
	DMA_InitTypeDef DMA_InitStruct;
	
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA2, ENABLE);
	
	DMA_DeInit( DMA2_Stream0 );																						// 初始化数据流
	
	DMA_InitStruct.DMA_PeripheralBaseAddr = (uint32_t)&ADC -> CDR;			// 源地址 -> ADC通用规则数据寄存器
	DMA_InitStruct.DMA_Channel = DMA_Channel_0;														// DMA通道
	DMA_InitStruct.DMA_Memory0BaseAddr = (uint32_t)&ADCData;							// 目标地址
	DMA_InitStruct.DMA_DIR = DMA_DIR_PeripheralToMemory;									// 传输方向(外设->内存)
	DMA_InitStruct.DMA_BufferSize = ADCDataLength;												// 数据大小
  DMA_InitStruct.DMA_PeripheralInc = DMA_PeripheralInc_Disable;					// 源地址是否递增
  DMA_InitStruct.DMA_MemoryInc = DMA_MemoryInc_Enable;									// 目标地址是否递增
  DMA_InitStruct.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Word;	// 源数据大小(字节)
  DMA_InitStruct.DMA_MemoryDataSize = DMA_MemoryDataSize_Word;					// 目标数据大小(字节)
  DMA_InitStruct.DMA_Mode = DMA_Mode_Circular;													// 工作模式
  DMA_InitStruct.DMA_Priority = DMA_Priority_High;
  DMA_InitStruct.DMA_FIFOMode = DMA_FIFOMode_Disable;         
  DMA_InitStruct.DMA_FIFOThreshold = DMA_FIFOThreshold_Full;
  DMA_InitStruct.DMA_MemoryBurst = DMA_MemoryBurst_Single;
  DMA_InitStruct.DMA_PeripheralBurst = DMA_PeripheralBurst_Single;
  DMA_Init( DMA2_Stream0 , &DMA_InitStruct );
	
	// 清除DMA2中断标志
	DMA_ClearFlag( DMA2_Stream0 , DMA_FLAG_TCIF0 );  
	// 使能传输完成时触发中断
	DMA_ITConfig( DMA2_Stream0 , DMA_IT_TC , ENABLE );  
	
	// 使能DMA2
	DMA_Cmd(DMA2_Stream0, ENABLE); 
}

// 采样传输DMA的中断初始化
void ADC_DMA_NVIC_Init()
{
	NVIC_InitTypeDef NVIC_InitStruct;
	
	// Configure DMA -> NVIC
	NVIC_InitStruct.NVIC_IRQChannel = DMA2_Stream0_IRQn;
	NVIC_InitStruct.NVIC_IRQChannelCmd = ENABLE;
	NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority = 1;
	NVIC_InitStruct.NVIC_IRQChannelSubPriority = 0;
	NVIC_Init( &NVIC_InitStruct );
}

// ADC采样定时器TIM3初始化 参数：初始化采样率
void ADC_TIM3_Init( float fs )
{
	TIM_TimeBaseInitTypeDef TIM_BaseInitStruct;
	
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);
	
	TIM_BaseInitStruct.TIM_Prescaler = (13125 - 1);
	TIM_BaseInitStruct.TIM_CounterMode = TIM_CounterMode_Up;
	TIM_BaseInitStruct.TIM_Period = (5 - 1);
	TIM_BaseInitStruct.TIM_ClockDivision = TIM_CKD_DIV1;
	TIM_BaseInitStruct.TIM_RepetitionCounter = 0;
	
	TIM_TimeBaseInit( TIM3 , &TIM_BaseInitStruct );
	
	TIM_SelectOutputTrigger( TIM3 , TIM_TRGOSource_Update );
	
	TIM_UpdateDisableConfig( TIM3 , DISABLE ); 
	
	//TIM_DMACmd( TIM3 , TIM_DMA_Update , ENABLE );
	
	TIM_Cmd( TIM3 , DISABLE );
	
	//Set_SamplingFre( fs );
}

/* ***************************** Custom Function Part       *****************************
 * 自定义函数区
 */

// 获取电压平均值(用于直流直接采集) 参数：两个ADC转换的电压的平均值(大小为2的数组)(输入指针)
void Get_DCVol( float vol[2] )
{
//	float temp_vol1 , temp_vol2;
//	uint32_t count;
//	
//	ADCData[ADCDataLength - 1] = 0;
//	TIM_Cmd( TIM3 , ENABLE );
//	while( ADCData[ADCDataLength - 1] == 0 );
//	TIM_Cmd( TIM3 , DISABLE );
//	
//	vol[0] = vol[1] = 0;
//	for( count = 0 ; count < ADCDataLength ; count ++ )
//	{
//		temp_vol1 = (float)( ADCData[count] & 0x0000ffff ) / 0xfff * BaseVol;
//		temp_vol2 = (float)( ADCData[count] >> 16 ) / 0xfff * BaseVol;
//		vol[0] = vol[0] + temp_vol1;
//		vol[1] = vol[1] + temp_vol2; 
//	}
//	vol[0] = vol[0] / ADCDataLength;
//	vol[1] = vol[1] / ADCDataLength;
}

// 将所有AD数据转换为电压(用于采集交流电压) 参数：1>ADC1转换的电压数据；2>ADC2转换的电压数据(输入两指针)
void Get_ACVol( double vol1_data[ADCDataLength] , double vol2_data[ADCDataLength] )
{
	uint32_t count;	//计数器
	
	// 最后一位清零
	ADCData[ADCDataLength - 1] = 0;
	// 使能TIM3，开始采样
	TIM_Cmd( TIM3 , ENABLE );
	// 最后一位有值则采样结束
	while( ADCData[ADCDataLength - 1] == 0 );
	// 关闭定时器( 后改为了使用DMA中断关闭 )
	//TIM_Cmd( TIM3 , DISABLE );
	
	// 将ADC数据转换为电压返回
	for( count = 0 ; count < ADCDataLength ; count ++ )
	{
		// 低16位为ADC1的数据
		vol1_data[count] = (double)( ADCData[count] & 0x0000ffff ) / 0xfff * BaseVol;
		// 高16位为ADC2的数据
		vol2_data[count] = (double)( ADCData[count] >> 16 ) / 0xfff * BaseVol;
	}
}
uint16_t Get_FreSpectrum( double vol_data[ADCDataLength] , double pha_data[ADCDataLength],double Harm[8] )
{
	uint16_t count , index = 0;		// 计数器；基波频点下标
	complex data[ADCDataLength];	// 复数数据组
	double vpp_max = 0;						// 最大幅值
	
	// 将电压数据转化为复数
	for( count = 0 ; count < ADCDataLength ; count ++ )	
	{
		data[count].real = vol_data[count];	// 实部为电压值
		data[count].imag = 0;								// 虚部为0
	}
	
	// 对数据做FFT
	fft( ADCDataLength , data );												
	
	// 对前半数据取模以及求出相角
	for( count = 0 ; count < ADCDataLength / 2 ; count ++ )	
	{
		vol_data[count] = sqrt(data[count].real * data[count].real + data[count].imag * data[count].imag);
		pha_data[count] = atan2( data[count].imag , data[count].real ) * 180 / PI;
	}
	
	// 提取直流量
	vol_data[0] = vol_data[0] / ADCDataLength;	// 第一个数据除以采样点数为直流分量
	
	// 提取谐波分量
	for( count = 1 ; count < ADCDataLength / 2 ; count ++ )
		vol_data[count] = vol_data[count] / ADCDataLength * 4;	// 对应频点模值除以采样点数乘以4得到幅值
	
	// 寻找基波频点(除直流外幅值最大的频率点)
	for( count = 1 ; count < ADCDataLength / 2 ; count ++ )
	{
		if( vol_data[count] > vpp_max )
		{
			vpp_max = vol_data[count];
			index = count;
		}
	}
//	memset(Harm,0,20);
//	Harm[0] = vol_data[0];
//	for(count = 1;index*count < ADCDataLength / 2 ; count ++)
//			Harm[count] = vol_data[index*count];
	
	return index;
}

void GetData(double *Vol_amp,double *Cur_amp,double *Vol_pha,double *Cur_pha,double *harm_vol,double *harm_cur)
{
	uint16_t index1,index2,i; 
	double amp1[ADCDataLength],amp2[ADCDataLength];
	double	pha1[ADCDataLength],pha2[ADCDataLength];
	Get_ACVol(amp1,amp2);
	index1=Get_FreSpectrum(amp1,pha1,harm_vol);
	index2=Get_FreSpectrum(amp2,pha2,harm_cur);
	
	memset(harm_vol,0,20);
	harm_vol[0] = amp1[0];
	for(i = 1;index1*i < ADCDataLength / 2 ; i ++)
	{
		harm_vol[i] = amp1[index1*i];//谐波幅度 
		Vol_amp[i] = amp1[index1*i];//谐波幅度
		Vol_pha[i] = pha1[index1]*i;//谐波相位
	}
	memset(harm_cur,0,20);
	harm_vol[0] = amp1[0];
	for(i = 1;index2*i < ADCDataLength / 2 ; i ++)
	{
		harm_cur[i] = amp2[index2*i];
		Cur_amp[i]  = amp2[index2*i];
		Cur_pha[i]  = pha2[index2*i];
	}		

//	u6_printf("index1 = %d\r\n",index1);
//	u6_printf("index2 = %d\r\n",index2);
	//FFT_Harmonic
}

// 设置TIM3采样率 参数：1>预设采样率 返回：实际采样率
float Set_SamplingFre( float fs )
{
	uint32_t psc = 1;
	uint32_t arr = 1;
	
	TIM_Cmd(TIM3 , DISABLE);						// 关闭定时器
	
	do																	// 循环查找满足条件的PSC和ARR值
	{
		arr = 84000000 / (fs * psc);
		psc ++;
	}
	while( arr > 65535 );
	psc --;
	
	fs = (float)84000000 / (psc * arr); // 由PSC和ARR算出实际采样率
	
	TIM3 -> ARR = arr - 1;							// 改变定时器重装载值改变采样率
	TIM3 -> PSC = psc - 1;							// 改变定时器分频系数改变采样率
	
	return fs;
}
 
double User_FixPhase( double pha )
{
	while( 1 )
	{
		if( pha < -180 )
			pha = pha + 360;
		else if( pha > 180 )
			pha = pha - 360;
		else
			return pha;
	}
}

/* ***************************** 						END 	   	     	*****************************/






