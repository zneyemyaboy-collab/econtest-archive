 #include "adc.h"
 #include "Delay.h"
 #include <stdio.h>
       
uint16_t ADCData[ADCDataLength];
uint8_t ADC_Sign = 0;
//初始化ADC
//这里我们仅以规则通道为例
//我们默认将开启通道0
void  MY_ADC_Init(void)
{
    MY_ADC_GPIO_Init();
    
    MY_ADC_Independent_Init();
    
    MY_ADC_DMA_Init();
    
    MY_ADC_DMA_NVIC_Init();
    
    MY_ADC_TIM3_Init(5000);
}

//采样GPIO口初始化
void MY_ADC_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA,ENABLE);
    
    //PA1 作为模拟通道输入引脚                         
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;       //模拟输入引脚
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    
    GPIO_Init(GPIOA, &GPIO_InitStructure); 
}

//ADC 独立模式 单通道 单次转换 初始化
void MY_ADC_Independent_Init(void)
{
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1, ENABLE);                       //使能ADC1通道时钟
    
    /*设置ADC时钟*/
    RCC_ADCCLKConfig(RCC_PCLK2_Div6);                                           //选择时钟6分频，ADCCLK = 72MHz / 6 = 12MHz
    
    /*规则组通道配置*/
    ADC_RegularChannelConfig(ADC1, ADC_Channel_1, 1, ADC_SampleTime_1Cycles5);  //规则组序列1的位置，配置为通道0
    
    ADC_InitTypeDef ADC_InitStructure;
    
    ADC_InitStructure.ADC_Mode = ADC_Mode_Independent;                          //独立模式
    ADC_InitStructure.ADC_ScanConvMode = DISABLE;                               //扫描模式 失能
    ADC_InitStructure.ADC_ContinuousConvMode = DISABLE;                         //连续模式 失能
    ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_T3_TRGO;      //外部触发方式 TIM3触发
    ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;                      //数据对齐方式 右对齐
    ADC_InitStructure.ADC_NbrOfChannel = 1;                                     //转换数量 1个
    
    ADC_Init(ADC1, &ADC_InitStructure);                                         //根据ADC_InitStruct中指定的参数初始化外设ADCx的寄存器

    /*DMA和ADC使能*/
    ADC_DMACmd(ADC1, ENABLE);                                                   //ADC1触发DMA1的信号使能
    ADC_Cmd(ADC1, ENABLE);                                                      //ADC1使能
    
    
    /*ADC校准*/
    ADC_ResetCalibration(ADC1);                         //固定流程，内部有电路会自动执行校准
    while (ADC_GetResetCalibrationStatus(ADC1) == SET);
    ADC_StartCalibration(ADC1);
    while (ADC_GetCalibrationStatus(ADC1) == SET);
    
    ADC_SoftwareStartConvCmd(ADC1, ENABLE);  // 手动触发首次转换
}


void MY_ADC_DMA_Init(void)
{
    RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA1 , ENABLE);
    
    DMA_DeInit(DMA1_Channel1);
    
    /*DMA初始化*/
    DMA_InitTypeDef DMA_InitStructure;                                          //定义结构体变量
    
    DMA_InitStructure.DMA_PeripheralBaseAddr = (uint32_t)&ADC1->DR;             //外设基地址，给定形参AddrA     从ADC1中的DR中去获取值
    DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_HalfWord; //外设数据宽度，选择半字，对应16为的ADC数据寄存器
    DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;            //外设地址自增，选择失能，始终以ADC数据寄存器为源
    DMA_InitStructure.DMA_MemoryBaseAddr = (uint32_t)ADCData;                  //存储器基地址，给定存放AD转换结果的全局数组ADCData
    DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_HalfWord;         //存储器数据宽度，选择半字，与源数据宽度对应
    DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;                     //存储器地址自增，选择使能，每次转运后，数组移到下一个位置
    DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralSRC;                          //数据传输方向，选择由外设到存储器，ADC数据寄存器转到数组
    DMA_InitStructure.DMA_BufferSize = ADCDataLength;                           //转运的数据大小（转运次数），与ADCDataLength一致
    DMA_InitStructure.DMA_Mode = DMA_Mode_Circular;                             //模式
    DMA_InitStructure.DMA_M2M = DMA_M2M_Disable;                                //存储器到存储器，选择失能，数据由ADC外设触发转运到存储器
    DMA_InitStructure.DMA_Priority = DMA_Priority_VeryHigh;                     //优先级
    DMA_Init(DMA1_Channel1, &DMA_InitStructure);                                //将结构体变量交给DMA_Init，配置DMA1的通道1
    
    //清除DMA1的中断标志
    DMA_ClearFlag(DMA1_FLAG_TC1);
    
    DMA_ITConfig(DMA1_Channel1,DMA_IT_TC,ENABLE);
    
    DMA_Cmd(DMA1_Channel1, ENABLE);                                             //DMA1的通道1使能
}

// 采样传输DMA的中断初始化
void MY_ADC_DMA_NVIC_Init(void)
{
    NVIC_InitTypeDef NVIC_InitStruct;

    // Configure DMA -> NVIC
    NVIC_InitStruct.NVIC_IRQChannel = DMA1_Channel1_IRQn;//由DMA的数据流到NVIC的中断通道
    NVIC_InitStruct.NVIC_IRQChannelCmd = ENABLE;
    NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority = 0;
    NVIC_InitStruct.NVIC_IRQChannelSubPriority = 0;

    NVIC_Init(&NVIC_InitStruct);
}

// ADC采样定时器TIM3初始化 参数：初始化采样率
void MY_ADC_TIM3_Init(float fs)
{
    TIM_TimeBaseInitTypeDef TIM_BaseInitStruct;

    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);

    TIM_BaseInitStruct.TIM_Prescaler = (1000 - 1);
    TIM_BaseInitStruct.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_BaseInitStruct.TIM_Period = (72 - 1);
    TIM_BaseInitStruct.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_BaseInitStruct.TIM_RepetitionCounter = 0;

    TIM_TimeBaseInit(TIM3, &TIM_BaseInitStruct);

    TIM_SelectOutputTrigger(TIM3, TIM_TRGOSource_Update);  //表示选择定时器的更新事件（Update Event）作为输出触发信号源。

    TIM_UpdateDisableConfig(TIM3, DISABLE); 

    TIM_Cmd(TIM3, DISABLE);

    Set_SamplingFre(fs);
}

float Set_SamplingFre(float fs)
{
    uint32_t psc = 1;
    uint32_t arr = 1;

    TIM_Cmd(TIM3, DISABLE); //关闭定时器

    do  //循环查找满足条件的PSC和ARR值
    {
        arr = 72000000 / (fs * psc);
        psc++;
    } while (arr > 65535);
    psc--;

    fs = (float)72000000 / (psc * arr);     //由PSC和ARR算出实际采样率

    TIM3->ARR = arr - 1;    //改变定时器重装载值改变采样率
    TIM3->PSC = psc - 1;    //改变定时器分频系数改变采样率

    return fs;
}


// 将所有AD数据转换为电压(用于采集交流电压) 参数：1>ADC1转换的电压数据；2>ADC2转换的电压数据(输入两指针)
void MY_Get_Vol(float vol_data[ADCDataLength])
{
    // 标志位清零
    ADC_Sign = 0;
    // 使能TIM3，开始采样
    TIM_Cmd(TIM3, ENABLE);
    // 标志位为1则采样结束
    while (ADC_Sign == 0);

    // 将ADC数据转换为电压返回
    for (uint32_t count = 0; count < ADCDataLength; count++)
    {
        // 低16位为ADC1的数据 取出数组元素的后16位 和4095的比值再乘以基准电压
        vol_data[count] = (float)(ADCData[count] & 0x0000ffff) / 0xfff * BaseVol;
    }
}

void DMA1_Channel1_IRQHandler()
{
    DMA_ClearFlag(DMA1_FLAG_TC1);//清除标志位

    TIM_Cmd(TIM3, DISABLE);
    
    ADC_Sign = 1;
}





















