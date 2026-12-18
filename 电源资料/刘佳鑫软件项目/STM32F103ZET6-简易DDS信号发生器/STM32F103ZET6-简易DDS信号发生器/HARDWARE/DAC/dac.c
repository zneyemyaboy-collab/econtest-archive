#include "dac.h"
#include "math.h"



// 波形数据数组
uint16_t WaveForm1[WAVE_LENGHT];
// 波形数据数组
uint16_t WaveForm2[WAVE_LENGHT]; 

uint16_t WaveBuffer[WAVE_LENGHT * 2];

// DAC1相关的配置
void DAC1_RCC_Configuration(void);
void DAC1_GPIO_Configuration(void);
void DAC1_DMA_Configuration(void);
void DAC1_TIM6_Configuration(uint32_t sample_rate);
void DAC1_Configuration(void);

// DAC2相关的配置
void DAC2_RCC_Configuration(void);
void DAC2_GPIO_Configuration(void);
void DAC2_DMA_Configuration(void);
void DAC2_TIM7_Configuration(uint32_t sample_rate);
void DAC2_Configuration(void);




void MY_DAC_Init(void)
{
    // 1. 时钟和GPIO配置
    DAC1_RCC_Configuration();
    DAC1_GPIO_Configuration();
    
    // 2. 生成波形数据（使用正确的三角波）
    Generate_SineWave(WaveForm1, WAVE_LENGHT, 3.3f);
    
    // 3. 外设配置（按正确顺序）
    DAC1_TIM6_Configuration(WAVE_LENGHT * 1000); 
    DAC1_Configuration();            // 配置DAC
    DAC1_DMA_Configuration();        // 配置DMA
    
    // 4. 启动顺序很重要！
    DMA_Cmd(DMA2_Channel3, ENABLE);  // 先启动DMA
    DAC_Cmd(DAC_Channel_1, ENABLE);  // 再启动DAC
    TIM_Cmd(TIM6, ENABLE);           // 最后启动TIM6
    
    
    // 1. 时钟和GPIO配置
    DAC2_RCC_Configuration();
    DAC2_GPIO_Configuration();
    
    // 2. 生成波形数据
    Generate_SineWave(WaveForm2, WAVE_LENGHT, 3.3f);
    
    // 3. 外设配置（按正确顺序）
    DAC2_TIM7_Configuration(WAVE_LENGHT * 1000);
    DAC2_Configuration();            // 配置DAC2
    DAC2_DMA_Configuration();        // 配置DMA
    
    // 4. 启动顺序很重要！
    DMA_Cmd(DMA2_Channel4, ENABLE);  // 先启动DMA
    DAC_Cmd(DAC_Channel_2, ENABLE);  // 再启动DAC2
    TIM_Cmd(TIM7, ENABLE);           // 最后启动TIM7
    
    
    DAC1_Set(0);    //关闭DAC1输出
    DAC2_Set(0);    //关闭DAC2输出
}


void DAC1_RCC_Configuration(void)
{
    // 开启DMA2时钟
    RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA2, ENABLE);
    
    // 开启DAC时钟
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_DAC, ENABLE);
    
    // 开启TIM6时钟
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM6, ENABLE);
    
    // 开启GPIOA时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
}

void DAC1_GPIO_Configuration(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    
    // 配置PA4为模拟输入（DAC1输出引脚）
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
}

void DAC1_DMA_Configuration(void)
{
    DMA_InitTypeDef DMA_InitStructure;
    
    // 先禁用DMA
    DMA_Cmd(DMA2_Channel3, DISABLE);
    
    // DMA2通道3用于DAC1
    DMA_DeInit(DMA2_Channel3);
    
    DMA_InitStructure.DMA_PeripheralBaseAddr = (uint32_t)&DAC->DHR12R1;
    DMA_InitStructure.DMA_MemoryBaseAddr = (uint32_t)WaveForm1;
    DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralDST;
    DMA_InitStructure.DMA_BufferSize = WAVE_LENGHT;
    DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;
    DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;
    DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_HalfWord;
    DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_HalfWord;
    DMA_InitStructure.DMA_Mode = DMA_Mode_Circular;
    DMA_InitStructure.DMA_Priority = DMA_Priority_High;
    DMA_InitStructure.DMA_M2M = DMA_M2M_Disable;
    
    DMA_Init(DMA2_Channel3, &DMA_InitStructure);
    
    // 使能DAC的DMA请求
    DAC_DMACmd(DAC_Channel_1, ENABLE);
}

void DAC1_TIM6_Configuration(uint32_t sample_rate)
{
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    
    // 先禁用TIM6
    DAC1_DISABLE();
    
    // 计算ARR值
    uint32_t arr_value = (72000000 / sample_rate) - 1;
    
    // 确保ARR值有效
    if (arr_value > 65535) {
        arr_value = 65535;
    }
    
    TIM_TimeBaseStructure.TIM_Period = arr_value;
    TIM_TimeBaseStructure.TIM_Prescaler = 0;
    TIM_TimeBaseStructure.TIM_ClockDivision = 0;
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
    
    TIM_TimeBaseInit(TIM6, &TIM_TimeBaseStructure);
    
    // 配置TIM6触发输出
    TIM_SelectOutputTrigger(TIM6, TIM_TRGOSource_Update);
}

void DAC1_Configuration(void)
{
    DAC_InitTypeDef DAC_InitStructure;
    
    // 先禁用DAC
    DAC_Cmd(DAC_Channel_1, DISABLE);
    
    DAC_InitStructure.DAC_Trigger = DAC_Trigger_T6_TRGO;
    DAC_InitStructure.DAC_WaveGeneration = DAC_WaveGeneration_None;
    DAC_InitStructure.DAC_OutputBuffer = DAC_OutputBuffer_Disable;
    DAC_InitStructure.DAC_LFSRUnmask_TriangleAmplitude = DAC_TriangleAmplitude_1;
    
    DAC_Init(DAC_Channel_1, &DAC_InitStructure);
}




void DAC2_RCC_Configuration(void)
{
    // 开启DMA2时钟（如果尚未开启）
    RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA2, ENABLE);
    
    // 开启DAC时钟（如果尚未开启）
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_DAC, ENABLE);
    
    // 开启TIM7时钟
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM7, ENABLE);
    
    // 开启GPIOA时钟（如果尚未开启）
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
}

void DAC2_GPIO_Configuration(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    
    // 配置PA5为模拟输入（DAC2输出引脚）
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_5;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
}

void DAC2_DMA_Configuration(void)
{
    DMA_InitTypeDef DMA_InitStructure;
    
    // 先禁用DMA
    DMA_Cmd(DMA2_Channel4, DISABLE);
    
    // DMA2通道4用于DAC2
    DMA_DeInit(DMA2_Channel4);
    
    DMA_InitStructure.DMA_PeripheralBaseAddr = (uint32_t)&DAC->DHR12R2;
    DMA_InitStructure.DMA_MemoryBaseAddr = (uint32_t)WaveForm2;
    DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralDST;
    DMA_InitStructure.DMA_BufferSize = WAVE_LENGHT;
    DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;
    DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;
    DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_HalfWord;
    DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_HalfWord;
    DMA_InitStructure.DMA_Mode = DMA_Mode_Circular;
    DMA_InitStructure.DMA_Priority = DMA_Priority_High;
    DMA_InitStructure.DMA_M2M = DMA_M2M_Disable;
    
    DMA_Init(DMA2_Channel4, &DMA_InitStructure);
    
    // 使能DAC2的DMA请求
    DAC_DMACmd(DAC_Channel_2, ENABLE);
}

void DAC2_TIM7_Configuration(uint32_t sample_rate)
{
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    
    // 先禁用TIM7
    TIM_Cmd(TIM7, DISABLE);
    
    // 计算ARR值
    uint32_t arr_value = (72000000 / sample_rate) - 1;
    
    // 确保ARR值有效
    if (arr_value > 65535) {
        arr_value = 65535;
    }
    
    TIM_TimeBaseStructure.TIM_Period = arr_value;
    TIM_TimeBaseStructure.TIM_Prescaler = 0;
    TIM_TimeBaseStructure.TIM_ClockDivision = 0;
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
    
    TIM_TimeBaseInit(TIM7, &TIM_TimeBaseStructure);
    
    // 配置TIM7触发输出
    TIM_SelectOutputTrigger(TIM7, TIM_TRGOSource_Update);
}

void DAC2_Configuration(void)
{
    DAC_InitTypeDef DAC_InitStructure;
    
    // 先禁用DAC2
    DAC_Cmd(DAC_Channel_2, DISABLE);
    
    DAC_InitStructure.DAC_Trigger = DAC_Trigger_T7_TRGO;
    DAC_InitStructure.DAC_WaveGeneration = DAC_WaveGeneration_None;
    DAC_InitStructure.DAC_OutputBuffer = DAC_OutputBuffer_Disable;
    DAC_InitStructure.DAC_LFSRUnmask_TriangleAmplitude = DAC_TriangleAmplitude_1;
    
    DAC_Init(DAC_Channel_2, &DAC_InitStructure);
}



// 正弦波生成函数
void Generate_SineWave(uint16_t *array, uint32_t size, float amplitude_ratio)
{
    uint32_t i;
    float radians_per_sample = 2.0f * 3.14159265f / size;
    
    for (i = 0; i < size; i++)
    {
        // 生成正弦波，范围 0 - 4095 (12位DAC)
        float value = (sinf(i * radians_per_sample) + 1.0f) * 0.5f; // 转换为0-1范围
        array[i] = (uint16_t)(value * (DAC_DHR_12BITS - 1) * (amplitude_ratio / 3.3));
    }
}

// 修改后的三角波生成函数
void Generate_TriangleWave(uint16_t *array, uint32_t size, float amplitude_ratio)
{
    uint32_t i;
    uint16_t max_value = (uint16_t)(4095 * (amplitude_ratio / 3.3));
    uint16_t mid_value = max_value / 2; // 中间值
    
    // 将波形分为三个等分段
    uint32_t quarter = size / 4;
    
    for (i = 0; i < size; i++)
    {
        if (i < quarter) {
            array[i] = mid_value + (i * (max_value - mid_value)) / quarter;
        } 
        else if (i < 2 * quarter) {
            array[i] = max_value - ((i - quarter) * (max_value - mid_value)) / quarter;
        }
        else  if (i < 3 * quarter) {
            array[i] = mid_value - ((i - quarter * 2) * (max_value - mid_value)) / quarter;
        }
        else{
            array[i] = ((i - quarter * 3) * (max_value - mid_value)) / quarter;
        }
    }
}

// 方波生成函数
void Generate_SquareWave(uint16_t *array, uint32_t size, float amplitude_ratio)
{
    uint32_t i;
    uint16_t max_value = (uint16_t)(DAC_DHR_12BITS * (amplitude_ratio / 3.3));
    
    for (i = 0; i < size; i++)
    {
        if (i < size / 2) {
            array[i] = max_value;  // 高电平
        } else {
            array[i] = 0;          // 低电平
        }
    }
}


void Set_Pha(u32 choice,u32 pha)
{
    u16* wave = choice == 0 ? WaveForm1 : WaveForm2;
    //先把缓冲数组幅值
    for(int i = 0;i < WAVE_LENGHT;i++)
    {
        WaveBuffer[i] = wave[i];
    } 
    for(int i = WAVE_LENGHT;i < WAVE_LENGHT * 2;i++)
    {
        WaveBuffer[i] = wave[i - WAVE_LENGHT];
    }
    //然后开始取出对应的部分赋值
    u32 start = 1.0 * pha / MAX_PHA * WAVE_LENGHT;
    for(int i = start;i < start + WAVE_LENGHT; i++)
    {
        wave[i - start] = WaveBuffer[i];
    }
}


float Set_DAC1_TIM6_Fre(float fs)
{
    uint32_t psc = 1;
    uint32_t arr = 1;

    TIM_Cmd(TIM6, DISABLE); //关闭定时器

    do  //循环查找满足条件的PSC和ARR值
    {
        arr = 72000000 / (fs * psc);
        psc++;
    } while (arr > 65535);
    psc--;

    fs = (float)72000000 / (psc * arr);     //由PSC和ARR算出实际采样率

    TIM6->ARR = arr - 1;    //改变定时器重装载值改变采样率
    TIM6->PSC = psc - 1;    //改变定时器分频系数改变采样率
    
    return fs;
}


float Set_DAC2_TIM7_Fre(float fs)
{
    uint32_t psc = 1;
    uint32_t arr = 1;

    DAC2_DISABLE(); //关闭定时器

    do  //循环查找满足条件的PSC和ARR值
    {
        arr = 72000000 / (fs * psc);
        psc++;
    } while (arr > 65535);
    psc--;

    fs = (float)72000000 / (psc * arr);     //由PSC和ARR算出实际采样率

    TIM7->ARR = arr - 1;    //改变定时器重装载值改变采样率
    TIM7->PSC = psc - 1;    //改变定时器分频系数改变采样率
    
    return fs;
}

void DAC1_Set(u32 choice)
{
    if(choice == 0) //关闭
    {
        DAC1_DISABLE();
    }
    else    //开启
    {
        DAC1_ENABLE();
    }
}

void DAC2_Set(u32 choice)
{
    if(choice == 0) //关闭
    {
        DAC2_DISABLE();
    }
    else    //开启
    {
        DAC2_ENABLE();
    }
}


void DAC1_ENABLE(void)
{
    TIM_Cmd(TIM6, ENABLE); //关闭DAC1定时器
}


void DAC2_ENABLE(void)
{
    TIM_Cmd(TIM7, ENABLE); //关闭DAC1定时器
}


void DAC1_DISABLE(void)
{
    TIM_Cmd(TIM6, DISABLE); //关闭DAC1定时器
}


void DAC2_DISABLE(void)
{
    TIM_Cmd(TIM7, DISABLE); //关闭DAC2定时器
}


/*
    DAC波形选择输出
*/
void DAC_Out_Wave_Choice(u32 choice, u32 wave_choice,float vol)
{
    u16* date = 0;
    //选着需要修改的输出的数据
    date = choice == 0 ? WaveForm1 : WaveForm2; 
    switch(wave_choice)
    {
        case 0:{
            Generate_SineWave(date, WAVE_LENGHT, vol);
            break;
        }
        case 1:{
            Generate_TriangleWave(date, WAVE_LENGHT, vol);
            break;
        }
        case 2:{
            Generate_SquareWave(date, WAVE_LENGHT, vol);
            break;
        }
    }
    
}



void Set_OUT1_Fre(float fs)
{
    float set_fs = fs * WAVE_LENGHT;       
    Set_DAC1_TIM6_Fre(set_fs);
}


void Set_OUT2_Fre(float fs)
{
    float set_fs = fs * WAVE_LENGHT;  
    Set_DAC2_TIM7_Fre(set_fs); 
}


float Judge_Fre(float fre)
{
    if(fre > MAX_TIM_FRE)
    {
        return MAX_TIM_FRE;
    } 
    if(fre < MIN_TIM_FRE)
    {
        return MIN_TIM_FRE;
    }
    return fre;
}

float Judge_Vol(float vol)
{
    if(vol > MAX_VOL)
    {
        return MAX_VOL;
    } 
    if(vol < MIN_VOL)
    {
        return MIN_VOL;
    }
    return vol;
}

float Judge_Pha(float pha)
{
    if(pha > MAX_PHA)
    {
        return MAX_PHA;
    } 
    if(pha < MIN_PHA)
    {
        return MIN_PHA;
    }
    return pha;
}



// DMA重置函数
void DAC1_DMA_Restart(void)
{
    // 禁用DMA - 使用标准库函数
    DMA_Cmd(DMA2_Channel3, DISABLE);
    
    delay_us(1);
    
    // 重置传输计数器 - 使用标准库函数
    DMA_SetCurrDataCounter(DMA2_Channel3, WAVE_LENGHT);
    
    // 重新使能DMA
    DMA_Cmd(DMA2_Channel3, ENABLE);
}

// DMA重置函数
void DAC2_DMA_Restart(void)
{
    // 禁用DMA - 使用标准库函数
    DMA_Cmd(DMA2_Channel4, DISABLE);
    
    delay_us(1);
    
    // 重置传输计数器 - 使用标准库函数
    DMA_SetCurrDataCounter(DMA2_Channel4, WAVE_LENGHT);
    
    // 重新使能DMA
    DMA_Cmd(DMA2_Channel4, ENABLE);
}



