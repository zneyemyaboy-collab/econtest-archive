#include "adc.h"		 

void ADC123_Init(void) 
{
    GPIO_InitTypeDef GPIO_InitStruct;
    ADC_InitTypeDef ADC_InitStruct;
    ADC_CommonInitTypeDef ADC_CommonInitStruct;

    /* 使能GPIOA和GPIOC的时钟 */
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA | RCC_AHB1Periph_GPIOC, ENABLE);

    /* 使能ADC1、ADC2和ADC3的时钟 */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1 | RCC_APB2Periph_ADC2 | RCC_APB2Periph_ADC3, ENABLE);

    /* 配置PA0和PA1为模拟输入模式 */
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1 | GPIO_Pin_3;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AN;
    GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_NOPULL;
    GPIO_Init(GPIOA, &GPIO_InitStruct);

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
    ADC_RegularChannelConfig(ADC1, ADC_Channel_0, 1, ADC_SampleTime_3Cycles); // ADC1常规通道配置为PA0
    /* ADC2常规通道配置 */
    ADC_RegularChannelConfig(ADC2, ADC_Channel_1, 1, ADC_SampleTime_3Cycles); // ADC2常规通道配置为PA1
    /* ADC3常规通道配置 */
    ADC_RegularChannelConfig(ADC3, ADC_Channel_3, 1, ADC_SampleTime_3Cycles); // ADC3常规通道配置为PA3

    /* 使能ADC1、ADC2和ADC3 */
    ADC_Cmd(ADC1, ENABLE);
    ADC_Cmd(ADC2, ENABLE);
    ADC_Cmd(ADC3, ENABLE);

    /* 触发第一次转换 */
    ADC_SoftwareStartConv(ADC1);
    ADC_SoftwareStartConv(ADC2);
    ADC_SoftwareStartConv(ADC3);
}
