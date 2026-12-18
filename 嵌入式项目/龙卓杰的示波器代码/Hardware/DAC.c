#include "stm32f10x.h"
#include "DAC.h"
#include "DMA.h"
/**
 * @brief  生成sin表
 * @param  无
 * @retval 无
 */
static double ddsSinWave(uint32_t t, uint32_t T,double cycle)
{
	
	t %= T;
	
	return sin(2 * 3.14159265358979 * t / T);//2pi* 0~1
}

//生成三角波的函数
static double ddsTriangleWave(uint32_t t,uint32_t T,double cycle)
{
	t %= T;
	
	if(t < (T/4) )
	{
		return 4.0f * t /T ;
	}
	else if(t < (T*3/4))
	{
		return 2.0f - 4.0f * t /T;
	}
	else
	{
		return 4.0f * t/T - 4.0f;
	}
}

//生成锯齿波的函数
static double ddsSawtoothWave(uint32_t t,uint32_t T,double cycle)
{
	t %= T;
	
	if(t <(T /2))
	{
		return 2.0 * t/T;
	}
	else
	{
		return 2.0f * t /T - 2.0f;
	}
}

//生成方波的函数
static double ddsSquareWave(uint32_t t,uint32_t T,double cycle)
{
	
	t %= T;
	
	if(t < (T*(cycle/100.0f)) )
	{
		return 1.0f;
	}
	else
	{
		return -1.0f;
	}
	
}








//dds结构体初始化
ddsStruct ddsStructData;

void ddsDataInit(int n)
{
    uint16_t i;
    
	//dds结构体中保存数据的数组初始化为0
    for(i=0 ; i<1000 ; i++)
    {
       ddsStructData.data[i] = 0;
    }
    
		//配置DDS结构体	波形 频率 占空比 峰值
    ddsStructData.wave = TRIANGLEWAE;
    ddsStructData.hz = freq_dac;
		ddsStructData.vpp = 3.0;
		ddsStructData.dutycycle = 50;
    ddsStructData.createWaveData = ddsTriangleWave;
       
		
}


//为DAC搬运数据的DMA初始化
void dacInit(void)
{
	
	GPIO_InitTypeDef GPIO_InitStruct;
  DMA_InitTypeDef  DMA_InitStruct;
  DAC_InitTypeDef  DAC_InitStruct;
	
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA,ENABLE);
  RCC_APB1PeriphClockCmd(RCC_APB1Periph_DAC,ENABLE);
	RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA2,ENABLE);
	
	//配置IO口 PA4和PA5都配置成模拟输入
	GPIO_InitStruct.GPIO_Pin =GPIO_Pin_4;				 // 端口配置
 	GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AIN; 		 //模拟输入
 	GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
 	GPIO_Init(GPIOA, &GPIO_InitStruct);	
	GPIO_SetBits(GPIOA,GPIO_Pin_4);

	
	//配置DAC1
	DAC_InitStruct.DAC_LFSRUnmask_TriangleAmplitude=DAC_LFSRUnmask_Bit0;
	DAC_InitStruct.DAC_OutputBuffer=DAC_OutputBuffer_Disable;//关闭DAC的输出缓存
	DAC_InitStruct.DAC_Trigger=DAC_Trigger_T4_TRGO;
	DAC_InitStruct.DAC_WaveGeneration=DAC_WaveGeneration_None;
	DAC_Init(DAC_Channel_1,&DAC_InitStruct);
	
  DMA_DeInit(DMA2_Channel3);//对DMA1的第五个数据流进行复位操作
	
	DAC_SetChannel1Data(DAC_Align_12b_R ,0);//12位通道右对齐
	
	DAC_Cmd(DAC_Channel_1,ENABLE);//使能DAC通道1开始数模转换
	
	DAC_DMACmd(DAC_Channel_1,ENABLE);//使能DAC通道1的DMA传输功能
    
  DAC_SoftwareTriggerCmd(DAC_Channel_1,ENABLE);//软件触发方式启动DAC的转换
    
}

/**
 * @brief   关闭dac输出 
 * @param  无
 * @retval 无
 */
void dacClose(void)
{
    DAC_Cmd(DAC_Channel_1,DISABLE);
    TIM_Cmd(TIM4,DISABLE);
}


/**
 * @brief   打开dac输出 
 * @param  无
 * @retval 无
 */
void dacOpen(void)
{
    DAC_Cmd(DAC_Channel_1,ENABLE);
    TIM_Cmd(TIM4,ENABLE);
}

/**
 * @brief  改变dds输出 
 * @param  无
 * @retval 无
 */
//根据函数传入的参数来确定DDS结构体中的相关参数
void setDDS(double vpp,uint32_t fre,double dutyCycle,waveEnum wave)//峰值频率占空比波形
{
    
     uint16_t i;
    float temp;
	
    static uint16_t preLength = 0;//用于保存上一次的数组长度。若数组长度不同则需要重新使能
//		TIM_Cmd(TIM4,DISABLE);//定时器4失能
    for(i=0 ; i<1000 ; i++)//初始化数组元素全为0
    {
       ddsStructData.data[i] = 0;
    }
    
		//频率越低则对应的周期时间越短，周期越短则取的点越少，数组长度越短
    if(fre < 500)
    {
        ddsStructData.length = 512;
    }
    else if(fre < 5000)
    {
        ddsStructData.length = 128;
    }
    else if(fre < 50000)
    {
        ddsStructData.length = 64;
    }
    else if(fre < 100000)
    {
       ddsStructData.length  = 32;
    }
		else if(fre < 200000)
    {
       ddsStructData.length  = 32;
    }
		else if(fre >= 200000)
    {
       ddsStructData.length  = 32;
    }
    else
    {
        ddsStructData.length  = 512;
    }
    
		//如果长度和上一次不相等，重新赋值并且初始化DAC
    if(preLength != ddsStructData.length)
    {
        preLength = ddsStructData.length;
        dacInit();
    }

		//根据枚举类型传入要生成波形的枚举类型，赋值结构体成员
    if(wave == SINWAVE)
    {
       ddsStructData.createWaveData = ddsSinWave;
    }
    else if(wave == TRIANGLEWAE)
    {
        ddsStructData.createWaveData = ddsTriangleWave;
    }
    else if(wave == SAWTOOTHWAVE)
    {
        ddsStructData.createWaveData = ddsSawtoothWave;
    }
    else if(wave == SQUAREWAVE)
    {
         ddsStructData.createWaveData = ddsSquareWave;
    }
   
		//配置结构体参数
    ddsStructData.wave = wave;
    
    ddsStructData.vpp = vpp;
    fre /= 2.0;//需要除以二，用于初始化定时器，因为采样信号至少是最高频率信号的两倍
    ddsStructData.hz = fre;
    
    ddsStructData.dutycycle = dutyCycle;
       
		//遍历DDS数据数组
    for(i=0 ; i<ddsStructData.length ; i++)
    {
        temp = ((ddsStructData.createWaveData(i,ddsStructData.length,ddsStructData.dutycycle) + 1.0f)/2.0f);//创建DDS波形数据
        ddsStructData.data[i] =  (uint16_t)(temp * (ddsStructData.vpp/3.3f) * 4095.0f);
    }
    
    timer4Init(ddsStructData.hz* ddsStructData.length );//初始化定时器4
	
		ddsStructData.hz *= 2;//结构体频率乘以二
	
    TIM_Cmd(TIM4,ENABLE);
    
}


void timer4Init(uint32_t hz)
{
	u32 period =72000000/hz;
	
	TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStruct;
	
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM4,ENABLE);
	
	TIM_TimeBaseInitStruct.TIM_ClockDivision=TIM_CKD_DIV1;//不进行预分频
	TIM_TimeBaseInitStruct.TIM_CounterMode=TIM_CounterMode_Up;
	TIM_TimeBaseInitStruct.TIM_Period=period-1;
	TIM_TimeBaseInitStruct.TIM_Prescaler=0;
	TIM_TimeBaseInit(TIM4,&TIM_TimeBaseInitStruct);
	
	TIM_SelectOutputTrigger(TIM4,TIM_TRGOSource_Update);//定时器4的输出触发源为更新事件，TIM6再发生更新事件时产生触发输出，这种配置通常用于将一个定时器的更新事件作为触发信号，用于触发其他外设和模块

	TIM_Cmd(TIM4,ENABLE);
}


//初始化DAC1		PA4引脚为模拟输入
void DAC1_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	DAC_InitTypeDef DAC_InitType;
	
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);//①使能 PA 时钟
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_DAC, ENABLE);//②使能 DAC 时钟
	
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;//模拟输入
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);//①初始化 GPIO
	
	DAC_InitType.DAC_Trigger=DAC_Trigger_None; //不使用触发功能 TEN1=0
	DAC_InitType.DAC_WaveGeneration=DAC_WaveGeneration_None;//不使用波形发生
	DAC_InitType.DAC_LFSRUnmask_TriangleAmplitude=DAC_LFSRUnmask_Bit0; //屏蔽、幅值设置
	DAC_InitType.DAC_OutputBuffer=DAC_OutputBuffer_Disable ;//输出缓存关闭
	DAC_Init(DAC_Channel_1,&DAC_InitType); //③初始化 DAC 通道 1
	
	DAC_Cmd(DAC_Channel_1, ENABLE); //④使能 DAC 通道 1
	
	DAC_SetChannel1Data(DAC_Align_12b_R , 0); //⑤12 位右对齐数据格式
	 
}


//输出电压设置
void DAC1_Vol_Set(float vol)//参数表示期望设置的输出电压值
{
   static float vref = 3.303;//参考电压的数值
	u16 temp = vol*4095/vref; //期望电压和参考电压的比值乘以4095得到DAC进行数据转换的值
	DAC_SetChannel1Data(DAC_Align_12b_R,temp);//12 位右对齐数据格式
}










