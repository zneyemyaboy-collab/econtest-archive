#include "ADC.h"

void Adc_Init(void)  //ADC通道初始化
{
    GPIO_InitTypeDef GPIO_InitStructure;
    ADC_InitTypeDef ADC_InitStructure; 
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1 | RCC_APB2Periph_GPIOB, ENABLE);  // 使能GPIOB, ADC1通道时钟
    RCC_ADCCLKConfig(RCC_PCLK2_Div6);  // 分频因子6时钟为72M/6=12MHz
    
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1;  // B0--->ADC_Channel_8  B1--->ADC_Channel_9
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;
    GPIO_Init(GPIOB, &GPIO_InitStructure);
    
    ADC_DeInit(ADC1);  // 将外设 ADC1 的全部寄存器重设为缺省值
    
    ADC_InitStructure.ADC_Mode = ADC_Mode_Independent;  // ADC工作模式: ADC1和ADC2工作在独立模式
    ADC_InitStructure.ADC_ScanConvMode = DISABLE;  // 模数转换工作在单通道模式
    ADC_InitStructure.ADC_ContinuousConvMode = ENABLE;  // 模数转换工作在连续转换模式
    ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None;  // 转换由软件而不是外部触发启动
    ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;  // ADC数据右对齐
    ADC_InitStructure.ADC_NbrOfChannel = 1;  // 顺序进行规则转换的ADC通道的数目
    ADC_Init(ADC1, &ADC_InitStructure);  // 根据ADC_InitStruct中指定的参数初始化外设ADCx的寄存器
    
    ADC_TempSensorVrefintCmd(ENABLE);  // 开启内部温度传感器
    ADC_Cmd(ADC1, ENABLE);  // 使能指定的ADC1
    
    ADC_ResetCalibration(ADC1);  // 重置指定的ADC1的复位寄存器
    while (ADC_GetResetCalibrationStatus(ADC1));  // 获取ADC1重置校准寄存器的状态,设置状态则等待
    
    ADC_StartCalibration(ADC1);  //
    while (ADC_GetCalibrationStatus(ADC1));  // 获取指定ADC1的校准程序,设置状态则等待
    
    ADC_SoftwareStartConvCmd(ADC1, ENABLE);
}

uint16_t Read_ADC(uint8_t channel)
{
    ADC_RegularChannelConfig(ADC1, channel, 1, ADC_SampleTime_55Cycles5);  // 配置ADC通道

    ADC_SoftwareStartConvCmd(ADC1, ENABLE);  // 启动软件转换
    while(!ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC));  // 等待转换完成
    
    return ADC_GetConversionValue(ADC1);  // 返回ADC值
}

float Get_Voltage(uint8_t channel)
{
    uint16_t adc_value = Read_ADC(channel);
    float voltage = (float)adc_value * 3.3 / 4096;
    return voltage;
}
