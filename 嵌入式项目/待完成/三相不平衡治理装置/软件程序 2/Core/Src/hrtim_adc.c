#include "hrtim_adc.h"
#include<string.h>

static ADC_HandleTypeDef hadc1;
static ADC_HandleTypeDef hadc2;
static HRTIM_HandleTypeDef hhrtim;
static DMA_HandleTypeDef hdma_adc;

static uint32_t adc_buffer[4];
static uint8_t is_running = 0;

void HRTIM_ADC_Simple_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    ADC_ChannelConfTypeDef sConfig = {0};
    ADC_MultiModeTypeDef multimode = {0};
    HRTIM_TimeBaseCfgTypeDef timebase_cfg = {0};
    HRTIM_TimerCfgTypeDef timer_cfg = {0};
    HRTIM_CompareCfgTypeDef compare_cfg = {0};
    HRTIM_OutputCfgTypeDef output_cfg = {0};

    __HAL_RCC_ADC12_CLK_ENABLE();
    __HAL_RCC_HRTIM1_CLK_ENABLE();
    __HAL_RCC_DMA1_CLK_ENABLE();
    __HAL_RCC_DMAMUX1_CLK_ENABLE();
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();

    GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1;
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    hdma_adc.Instance = DMA1_Channel1;
    hdma_adc.Init.Request = DMA_REQUEST_ADC1;
    hdma_adc.Init.Direction = DMA_PERIPH_TO_MEMORY;
    hdma_adc.Init.PeriphInc = DMA_PINC_DISABLE;
    hdma_adc.Init.MemInc = DMA_MINC_ENABLE;
    hdma_adc.Init.PeriphDataAlignment = DMA_PDATAALIGN_WORD;
    hdma_adc.Init.MemDataAlignment = DMA_MDATAALIGN_WORD;
    hdma_adc.Init.Mode = DMA_CIRCULAR;
    hdma_adc.Init.Priority = DMA_PRIORITY_VERY_HIGH;
    HAL_DMA_Init(&hdma_adc);

    hadc1.Instance = ADC1;
    hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
    hadc1.Init.Resolution = ADC_RESOLUTION_12B;
    hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
    hadc1.Init.GainCompensation = 0;
    hadc1.Init.ScanConvMode = ADC_SCAN_ENABLE;
    hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
    hadc1.Init.LowPowerAutoWait = DISABLE;
    hadc1.Init.ContinuousConvMode = ENABLE;
    hadc1.Init.NbrOfConversion = 2;
    hadc1.Init.DiscontinuousConvMode = DISABLE;
    hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
    hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
    hadc1.Init.DMAContinuousRequests = ENABLE;
    hadc1.Init.Overrun = ADC_OVR_DATA_PRESERVED;
    hadc1.Init.OversamplingMode = DISABLE;
    HAL_ADC_Init(&hadc1);

    __HAL_LINKDMA(&hadc1, DMA_Handle, hdma_adc);

    sConfig.Channel = ADC_CHANNEL_1;
    sConfig.Rank = ADC_REGULAR_RANK_1;
    sConfig.SamplingTime = ADC_SAMPLETIME_640CYCLES_5;
    sConfig.SingleDiff = ADC_SINGLE_ENDED;
    sConfig.OffsetNumber = ADC_OFFSET_NONE;
    sConfig.Offset = 0;
    HAL_ADC_ConfigChannel(&hadc1, &sConfig);

    sConfig.Channel = ADC_CHANNEL_2;
    sConfig.Rank = ADC_REGULAR_RANK_2;
    HAL_ADC_ConfigChannel(&hadc1, &sConfig);

    hadc2.Instance = ADC2;
    hadc2.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
    hadc2.Init.Resolution = ADC_RESOLUTION_12B;
    hadc2.Init.DataAlign = ADC_DATAALIGN_RIGHT;
    hadc2.Init.GainCompensation = 0;
    hadc2.Init.ScanConvMode = ADC_SCAN_ENABLE;
    hadc2.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
    hadc2.Init.LowPowerAutoWait = DISABLE;
    hadc2.Init.ContinuousConvMode = DISABLE;
    hadc2.Init.NbrOfConversion = 2;
    hadc2.Init.DiscontinuousConvMode = DISABLE;
    hadc2.Init.ExternalTrigConv = ADC_SOFTWARE_START;
    hadc2.Init.DMAContinuousRequests = DISABLE;
    hadc2.Init.Overrun = ADC_OVR_DATA_PRESERVED;
    hadc2.Init.OversamplingMode = DISABLE;
    HAL_ADC_Init(&hadc2);

    sConfig.Channel = ADC_CHANNEL_1;
    sConfig.Rank = ADC_REGULAR_RANK_1;
    HAL_ADC_ConfigChannel(&hadc2, &sConfig);

    sConfig.Channel = ADC_CHANNEL_2;
    sConfig.Rank = ADC_REGULAR_RANK_2;
    HAL_ADC_ConfigChannel(&hadc2, &sConfig);

    multimode.Mode = ADC_DUALMODE_REGSIMULT;
    multimode.DMAAccessMode = ADC_DMAACCESSMODE_12_10_BITS;
    multimode.TwoSamplingDelay = ADC_TWOSAMPLINGDELAY_1CYCLE;
    HAL_ADCEx_MultiModeConfigChannel(&hadc1, &multimode);

    HAL_ADCEx_Calibration_Start(&hadc1, ADC_SINGLE_ENDED);
    HAL_ADCEx_Calibration_Start(&hadc2, ADC_SINGLE_ENDED);

    hhrtim.Instance = HRTIM1;
    hhrtim.Init.HRTIMInterruptResquests = HRTIM_IT_NONE;
    hhrtim.Init.SyncOptions = HRTIM_SYNCOPTION_NONE;
    HAL_HRTIM_Init(&hhrtim);

    timebase_cfg.Period = 8500;
    timebase_cfg.RepetitionCounter = 0;
    timebase_cfg.PrescalerRatio = HRTIM_PRESCALERRATIO_DIV1;
    timebase_cfg.Mode = HRTIM_MODE_CONTINUOUS;
    HAL_HRTIM_TimeBaseConfig(&hhrtim, HRTIM_TIMERINDEX_TIMER_B, &timebase_cfg);

    timer_cfg.InterruptRequests = HRTIM_TIM_IT_NONE;
    timer_cfg.DMARequests = HRTIM_TIM_DMA_NONE;
    timer_cfg.DMASrcAddress = 0;
    timer_cfg.DMADstAddress = 0;
    timer_cfg.DMASize = 0;
    timer_cfg.HalfModeEnable = HRTIM_HALFMODE_DISABLED;
    timer_cfg.StartOnSync = HRTIM_SYNCSTART_DISABLED;
    timer_cfg.ResetOnSync = HRTIM_SYNCRESET_DISABLED;
    timer_cfg.DACSynchro = HRTIM_DACSYNC_NONE;
    timer_cfg.PreloadEnable = HRTIM_PRELOAD_ENABLED;
    timer_cfg.UpdateGating = HRTIM_UPDATEGATING_INDEPENDENT;
    timer_cfg.BurstMode = HRTIM_TIMERBURSTMODE_MAINTAINCLOCK;
    timer_cfg.RepetitionUpdate = HRTIM_UPDATEONREPETITION_DISABLED;
    timer_cfg.PushPull = HRTIM_TIMPUSHPULLMODE_DISABLED;
    timer_cfg.FaultEnable = 0;
    HAL_HRTIM_WaveformTimerConfig(&hhrtim, HRTIM_TIMERINDEX_TIMER_B, &timer_cfg);

    compare_cfg.CompareValue = 2125;
    HAL_HRTIM_WaveformCompareConfig(&hhrtim, HRTIM_TIMERINDEX_TIMER_B, HRTIM_COMPAREUNIT_1, &compare_cfg);

    compare_cfg.CompareValue = 6375;
    HAL_HRTIM_WaveformCompareConfig(&hhrtim, HRTIM_TIMERINDEX_TIMER_B, HRTIM_COMPAREUNIT_2, &compare_cfg);

    compare_cfg.CompareValue = 4250;
    HAL_HRTIM_WaveformCompareConfig(&hhrtim, HRTIM_TIMERINDEX_TIMER_B, HRTIM_COMPAREUNIT_3, &compare_cfg);

    output_cfg.Polarity = HRTIM_OUTPUTPOLARITY_HIGH;
    output_cfg.SetSource = HRTIM_OUTPUTSET_TIMCMP1;
    output_cfg.ResetSource = HRTIM_OUTPUTRESET_TIMCMP2;
    output_cfg.IdleMode = HRTIM_OUTPUTIDLEMODE_NONE;
    output_cfg.IdleLevel = HRTIM_OUTPUTIDLELEVEL_INACTIVE;
    output_cfg.FaultLevel = HRTIM_OUTPUTFAULTLEVEL_NONE;
    output_cfg.ChopperModeEnable = HRTIM_OUTPUTCHOPPERMODE_DISABLED;
    output_cfg.BurstModeEntryDelayed = HRTIM_OUTPUTBURSTMODEENTRY_REGULAR;
    HAL_HRTIM_WaveformOutputConfig(&hhrtim, HRTIM_TIMERINDEX_TIMER_B, HRTIM_OUTPUT_TB1, &output_cfg);

    output_cfg.SetSource = HRTIM_OUTPUTSET_TIMCMP2;
    output_cfg.ResetSource = HRTIM_OUTPUTRESET_TIMCMP1;
    HAL_HRTIM_WaveformOutputConfig(&hhrtim, HRTIM_TIMERINDEX_TIMER_B, HRTIM_OUTPUT_TB2, &output_cfg);


    HAL_NVIC_SetPriority(DMA1_Channel1_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(DMA1_Channel1_IRQn);
}

void HRTIM_ADC_Simple_Start(void)
{
    if (is_running) {
        return;
    }

    HAL_ADCEx_MultiModeStart_DMA(&hadc1, (uint32_t*)adc_buffer, 4);
    
    HAL_HRTIM_WaveformOutputStart(&hhrtim, HRTIM_OUTPUT_TB1 | HRTIM_OUTPUT_TB2);
    HAL_HRTIM_WaveformCounterStart(&hhrtim, HRTIM_TIMERID_TIMER_B);
    
    is_running = 1;
}

void HRTIM_ADC_Simple_Stop(void)
{
    if (!is_running) {
        return;
    }

    HAL_HRTIM_WaveformCounterStop(&hhrtim, HRTIM_TIMERID_TIMER_B);
    HAL_HRTIM_WaveformOutputStop(&hhrtim, HRTIM_OUTPUT_TB1 | HRTIM_OUTPUT_TB2);
    HAL_ADCEx_MultiModeStop_DMA(&hadc1);
    
    is_running = 0;
}

uint32_t HRTIM_ADC_Simple_GetValue(uint8_t channel)
{
    if (channel >= 4) {
        return 0xFFFFFFFF;
    }
    return adc_buffer[channel];
}

void DMA1_Channel1_IRQHandler(void)
{
    HAL_DMA_IRQHandler(&hdma_adc);
}

