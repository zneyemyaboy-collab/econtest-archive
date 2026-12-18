#include "adc.h"		 
#include "delay.h"

void ADC123_Init(void) 
{
    GPIO_InitTypeDef GPIO_InitStruct;
    ADC_InitTypeDef ADC_InitStruct;
    ADC_CommonInitTypeDef ADC_CommonInitStruct;

    /* 使能GPIOA和GPIOC的时钟 */
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA | RCC_AHB1Periph_GPIOC, ENABLE);

    /* 使能ADC1、ADC2和ADC3的时钟 */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1 | RCC_APB2Periph_ADC2 | RCC_APB2Periph_ADC3, ENABLE);

    /* 配置引脚为模拟输入模式 */
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1 | GPIO_Pin_2 | GPIO_Pin_4;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AN;
    GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_NOPULL;
    GPIO_Init(GPIOC, &GPIO_InitStruct);

    /* ADC1和ADC2共同配置 */
    ADC_CommonInitStruct.ADC_Mode = ADC_Mode_Independent;
    ADC_CommonInitStruct.ADC_Prescaler = ADC_Prescaler_Div2; // 假设PCLK2经过4分频，设置ADC时钟频率为84MHz/4=21MHz
    ADC_CommonInitStruct.ADC_DMAAccessMode = ADC_DMAAccessMode_Disabled; // 禁止DMA访问模式
    ADC_CommonInitStruct.ADC_TwoSamplingDelay = ADC_TwoSamplingDelay_5Cycles; // 配置两个采样阶段之间的延迟为20个时钟周期
    ADC_CommonInit(&ADC_CommonInitStruct);

    /* ADC1和ADC2配置 */
    ADC_InitStruct.ADC_Resolution = ADC_Resolution_12b; // 设置ADC分辨率为12位
    ADC_InitStruct.ADC_ScanConvMode = ENABLE; // 开启扫描模式
    ADC_InitStruct.ADC_ContinuousConvMode = ENABLE; // 开启连续转换模式
    ADC_InitStruct.ADC_ExternalTrigConvEdge = ADC_ExternalTrigConvEdge_None; // 禁止外部触发转换
 //   ADC_InitStruct.ADC_ExternalTrigConv = ADC_ExternalTrigConv_T2_TRGO; // 使用定时器2触发转换
    ADC_InitStruct.ADC_DataAlign = ADC_DataAlign_Right; // 数据右对齐
    ADC_InitStruct.ADC_NbrOfConversion = 1; // 每个ADC的转换个数为1
    ADC_Init(ADC1, &ADC_InitStruct); // 配置ADC1
    ADC_Init(ADC2, &ADC_InitStruct); // 配置ADC2
    ADC_Init(ADC3, &ADC_InitStruct); // 配置ADC3

    /* ADC1常规通道配置 */
    ADC_RegularChannelConfig(ADC1, ADC_Channel_10, 1, ADC_SampleTime_3Cycles); // ADC1常规通道配置为PA1
    /* ADC2常规通道配置 */
    ADC_RegularChannelConfig(ADC2, ADC_Channel_11, 1, ADC_SampleTime_3Cycles); // ADC2常规通道配置为PA2
    /* ADC3常规通道配置 */
    ADC_RegularChannelConfig(ADC3, ADC_Channel_12, 1, ADC_SampleTime_3Cycles); // ADC3常规通道配置为PA3
//    ADC_RegularChannelConfig(ADC3, ADC_Channel_14, 1, ADC_SampleTime_3Cycles); // ADC3常规通道配置为PA3

    /* 使能ADC1、ADC2和ADC3 */
    ADC_Cmd(ADC1, ENABLE);
    ADC_Cmd(ADC2, ENABLE);
    ADC_Cmd(ADC3, ENABLE);

    /* 触发第一次转换 */
    ADC_SoftwareStartConv(ADC1);
    ADC_SoftwareStartConv(ADC2);
    ADC_SoftwareStartConv(ADC3);
}



// 定义浮点型别名
typedef volatile float vfloat;

// 采样配置
#define ADC_SAMPLE_PNUM   4  // 每通道采样次数
#define ADC_SAMPLE_CNUM   3  // 通道数

// ADC参数
#define ADC_REF_VOLTAGE 3.3f    // ADC参考电压3.3V
#define ADC_RESOLUTION  4095.0f // 12位ADC最大值

// 数据存储数组
vu16 AD_Value_Int[ADC_SAMPLE_PNUM][ADC_SAMPLE_CNUM];  // 原始整数存储
vfloat AD_Value[ADC_SAMPLE_PNUM][ADC_SAMPLE_CNUM];     // 转换后的浮点存储
vfloat After_filter[ADC_SAMPLE_CNUM];                   // 滤波结果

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
    DMA_InitStructure.DMA_Memory0BaseAddr = (uint32_t)AD_Value_Int;//存储器地址指向整数数组
    DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralToMemory;//数据方向外设到存储器
    DMA_InitStructure.DMA_BufferSize = ADC_SAMPLE_PNUM * ADC_SAMPLE_CNUM;//开辟dma空间
    DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;//DMA外设地址固定
    DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;//存储器地址向上生长
    DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_HalfWord;//外设数据半字模式(ADC数据12位)
    DMA_InitStructure.DMA_MemoryDataSize = DMA_PeripheralDataSize_HalfWord;//存储器半字模式
    DMA_InitStructure.DMA_Priority = DMA_Priority_High;//优先级高
    DMA_InitStructure.DMA_Mode = DMA_Mode_Circular;//循环转换模式
    DMA_InitStructure.DMA_FIFOMode = DMA_FIFOMode_Disable;//禁止FIFO
    DMA_InitStructure.DMA_FIFOThreshold = DMA_FIFOThreshold_HalfFull;//FIFO的值
    DMA_InitStructure.DMA_MemoryBurst = DMA_MemoryBurst_Single;//单次传输
    DMA_InitStructure.DMA_PeripheralBurst = DMA_PeripheralBurst_Single;//单次传输
    DMA_Init(DMA2_Stream0, &DMA_InitStructure);//初始化

    //初始化ADC1通道 PA口
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1 | GPIO_Pin_2;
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
    ADC_InitStructure.ADC_ScanConvMode = ENABLE;//扫描模式
    ADC_InitStructure.ADC_ContinuousConvMode = ENABLE;//连续转换
    ADC_InitStructure.ADC_ExternalTrigConvEdge = ADC_ExternalTrigConvEdge_None;//禁止触发检测，使用软件触发
    ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;//右对齐	
    ADC_InitStructure.ADC_NbrOfConversion = ADC_SAMPLE_CNUM;//顺序进行规则转换的ADC通道的数目
    ADC_Init(ADC1, &ADC_InitStructure);//ADC初始化

    ADC_DMARequestAfterLastTransferCmd(ADC1, ENABLE);
    ADC_DMACmd(ADC1, ENABLE);//启用DMA传输
    ADC_Cmd(ADC1, ENABLE);//开启AD转换器

    DMA_Cmd(DMA2_Stream0, ENABLE);//开启DMA传输
    
    // 配置ADC 通道的转换顺序和采样时间
    ADC_RegularChannelConfig(ADC1, ADC_Channel_10, 1, ADC_SampleTime_28Cycles);	//配置采样时间
    ADC_RegularChannelConfig(ADC1, ADC_Channel_11, 2, ADC_SampleTime_28Cycles);	//配置采样时间
    ADC_RegularChannelConfig(ADC1, ADC_Channel_12, 3, ADC_SampleTime_28Cycles);	//配置采样时间

    ADC_SoftwareStartConv(ADC1);//启动软件转换
}

// 将整数采样值转换为浮点电压值
void ADC_IntToFloat(void) 
{
    for (u8 p = 0; p < ADC_SAMPLE_PNUM; p++) 
	{
        for (u8 c = 0; c < ADC_SAMPLE_CNUM; c++) 
		{
            // 转换为浮点数电压值
            AD_Value[p][c] = (float)AD_Value_Int[p][c] * (ADC_REF_VOLTAGE / ADC_RESOLUTION);
        }
    }
}

// 读取通道电压值（浮点型滤波结果）
float ADC_Value(u8 Channel) 
{
    float sum = 0.0f;
    u8 number;

    for (number = 0; number < ADC_SAMPLE_PNUM; number++) 
	{
        sum += AD_Value[number][Channel];  // 累加浮点采样值
    }

    // 计算平均值并存储结果
    After_filter[Channel] = sum / (float)ADC_SAMPLE_PNUM;
    return After_filter[Channel];
}