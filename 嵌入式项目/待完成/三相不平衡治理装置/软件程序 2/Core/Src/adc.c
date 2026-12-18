/**
  ******************************************************************************
  * @file    adc.c
  * @brief   ADC 驱动：10 通道 HRTIM 同步采样 + 逐通道偏置自动校准
  *
  * 一、采样体制
  *   五个 ADC 全部配置为：HRTIM ADC 触发 1（Timer A CMP3，20kHz，见
  *   hrtim_spwm.c 的 HRTIM_ADCTrigger 配置）外部触发 + 扫描规则组 +
  *   DMA 循环搬运。每个 PWM 周期，10 路信号由同一触发事件启动采样，
  *   结果落在 main.c 定义的 ADCx_Data[] 缓冲中；ADC1 完整序列的 DMA
  *   完成事件作为 20kHz 控制数据就绪标志。
  *
  * 二、通道总表（改动引脚或秩序时，务必同步改 adc.h 索引宏，
  *     ADC_TestMapping() 上电自检会核对一致性）
  *
  *   | ADC  | rank | 通道       | 引脚  | 信号          | 缓冲下标宏        |
  *   |------|------|-----------|-------|---------------|-------------------|
  *   | ADC1 | 1    | IN3       | PA2   | 相电压 Ua     | ADC1_UA_INDEX =0  |
  *   | ADC1 | 2    | IN4       | PA3   | 负载电流 iLc  | ADC1_ILC_INDEX=1  |
  *   | ADC1 | 3    | IN1       | PA0   | 源电流 Isa    | ADC1_ISA_INDEX=2  |
  *   | ADC2 | 1    | IN17      | PA4   | 相电压 Ub     | ADC2_UB_INDEX =0  |
  *   | ADC2 | 2    | IN12      | PB2   | 源电流 Isc    | ADC2_ISC_INDEX=1  |
  *   | ADC3 | 1    | IN2       | PE9   | 相电压 Uc     | ADC3_UC_INDEX =0  |
  *   | ADC3 | 2    | IN1       | PB1   | 源电流 Isb    | ADC3_ISB_INDEX=1  |
  *   | ADC3 | 3    | IN3       | PE13  | 母线电压      | ADC3_VBUS_INDEX=2 |
  *   | ADC4 | 1    | IN1       | PE14  | 负载电流 iLa  | ADC4_ILA_INDEX=0  |
  *   | ADC5 | 1    | IN6       | PE8   | 负载电流 iLb  | ADC5_ILB_INDEX=0  |
  *
  *   DMA 映射：ADC1..ADC5 -> DMA1_Channel1..5（32 位、循环、高优先级）
  *
  * 三、偏置自动校准（自 2024省赛A题 工程原样移植）
  *   电压/电流经霍尔传感器后都"骑"在约 1.65V(≈2048 counts) 的静态中点上，
  *   ADC_CalibrateChannelOffset() 实测每一路的真实中点：采样窗凑整到
  *   整数个工频周期，50Hz 正弦分量在整周期均值中抵消、只剩直流中点，
  *   因此带电也能标定；含均值合法窗、削顶保护与失败重试。
  *   母线电压为单极性直流信号，没有中点，不参与此类校准。
  ******************************************************************************
  */

#include "adc.h"

/*============================================================================
 * ADC 句柄与 DMA 句柄
 *============================================================================*/
ADC_HandleTypeDef hadc1;
ADC_HandleTypeDef hadc2;
ADC_HandleTypeDef hadc3;
ADC_HandleTypeDef hadc4;
ADC_HandleTypeDef hadc5;

DMA_HandleTypeDef hdma_adc1;
DMA_HandleTypeDef hdma_adc2;
DMA_HandleTypeDef hdma_adc3;
DMA_HandleTypeDef hdma_adc4;
DMA_HandleTypeDef hdma_adc5;

/*============================================================================
 * 偏置校准参数（沿用源工程验证过的取值）
 *============================================================================*/
#define ADC_OFFSET_SAMPLE_COUNT          256U  /* 基础采样点数(会向上凑整周期) */
#define ADC_OFFSET_SETTLE_TIME_MS         50U  /* 校准前静置时间 */
#define ADC_OFFSET_SAMPLE_INTERVAL_MS      1U  /* 采样节拍 */
#define ADC_OFFSET_DEFAULT_COUNTS       2048U  /* 失败兜底值(=1.65V 标称中点) */
#define ADC_OFFSET_VALID_MIN_COUNTS     1024U  /* 均值合法窗下限(0.825V) */
#define ADC_OFFSET_VALID_MAX_COUNTS     3072U  /* 均值合法窗上限(2.475V) */
#define ADC_OFFSET_MAX_SPAN_COUNTS       200U  /* 视为"静态"的最大波动幅度 */
#define ADC_12BIT_MASK                 0x0FFFU

#define ADC_CAL_RETRY_COUNT                3U  /* 校准失败整体重试轮数 */
#define ADC_CAL_CLIP_GUARD                 8U  /* 削顶判定保护带(counts) */
#define ADC_CAL_LINE_PERIOD_MS            20U  /* 工频周期: 50Hz = 20ms */
#if (ADC_CAL_LINE_PERIOD_MS % ADC_OFFSET_SAMPLE_INTERVAL_MS) != 0
#error "采样节拍必须整除工频周期，否则交流分量无法在整周期均值中抵消"
#endif

/*============================================================================
 * 偏置校准结果存储：每路一个变量（与源工程用法一致），默认 2048 = 1.65V 中点
 *============================================================================*/
uint16_t adc_offset_Ua  = ADC_OFFSET_DEFAULT_COUNTS;
uint16_t adc_offset_Ub  = ADC_OFFSET_DEFAULT_COUNTS;
uint16_t adc_offset_Uc  = ADC_OFFSET_DEFAULT_COUNTS;
uint16_t adc_offset_ILa = ADC_OFFSET_DEFAULT_COUNTS;
uint16_t adc_offset_ILb = ADC_OFFSET_DEFAULT_COUNTS;
uint16_t adc_offset_ILc = ADC_OFFSET_DEFAULT_COUNTS;
uint16_t adc_offset_ISa = ADC_OFFSET_DEFAULT_COUNTS;
uint16_t adc_offset_ISb = ADC_OFFSET_DEFAULT_COUNTS;
uint16_t adc_offset_ISc = ADC_OFFSET_DEFAULT_COUNTS;
uint8_t  adc_offset_calibration_ok = 0U;
uint32_t adc_offset_fail_mask = 0xFFFFFFFFU;  /* 上电视为"未校准"，校准后刷新 */

/* DMA 缓冲定义在 main.c，这里按源工程的方式引用 */
extern uint32_t ADC1_Data[ADC1_BUFFER_SIZE];
extern uint32_t ADC2_Data[ADC2_BUFFER_SIZE];
extern uint32_t ADC3_Data[ADC3_BUFFER_SIZE];
extern uint32_t ADC4_Data[ADC4_BUFFER_SIZE];
extern uint32_t ADC5_Data[ADC5_BUFFER_SIZE];

static uint32_t HAL_RCC_ADC12_CLK_ENABLED = 0;
static uint32_t HAL_RCC_ADC345_CLK_ENABLED = 0;

/*============================================================================
 * 时钟与公共配置辅助函数
 *============================================================================*/
static void ADC12_PeriphClockConfig(void)
{
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC12;
  PeriphClkInit.Adc12ClockSelection = RCC_ADC12CLKSOURCE_SYSCLK;

  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }

  HAL_RCC_ADC12_CLK_ENABLED++;
  if (HAL_RCC_ADC12_CLK_ENABLED == 1)
  {
    __HAL_RCC_ADC12_CLK_ENABLE();
  }
}

static void ADC345_PeriphClockConfig(void)
{
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC345;
  PeriphClkInit.Adc345ClockSelection = RCC_ADC345CLKSOURCE_SYSCLK;

  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }

  HAL_RCC_ADC345_CLK_ENABLED++;
  if (HAL_RCC_ADC345_CLK_ENABLED == 1)
  {
    __HAL_RCC_ADC345_CLK_ENABLE();
  }
}

/* DMA 统一配置：32 位、外设->内存、循环模式、高优先级 */
static void ADC_DMA_Config(ADC_HandleTypeDef *adcHandle,
                           DMA_HandleTypeDef *hdma,
                           DMA_Channel_TypeDef *instance,
                           uint32_t request,
                           IRQn_Type irq)
{
  hdma->Instance = instance;
  hdma->Init.Request = request;
  hdma->Init.Direction = DMA_PERIPH_TO_MEMORY;
  hdma->Init.PeriphInc = DMA_PINC_DISABLE;
  hdma->Init.MemInc = DMA_MINC_ENABLE;
  hdma->Init.PeriphDataAlignment = DMA_PDATAALIGN_WORD;
  hdma->Init.MemDataAlignment = DMA_MDATAALIGN_WORD;
  hdma->Init.Mode = DMA_CIRCULAR;
  hdma->Init.Priority = DMA_PRIORITY_HIGH;

  if (HAL_DMA_Init(hdma) != HAL_OK)
  {
    Error_Handler();
  }

  __HAL_LINKDMA(adcHandle, DMA_Handle, *hdma);

  HAL_NVIC_SetPriority(irq, 0, 0);
  HAL_NVIC_EnableIRQ(irq);
}

/* ADC1 有两个 47.5 周期和一个 24.5 周期采样 rank，是当前映射中
 * 转换时间最长的序列。
 * 它的 DMA 传输完成事件发生时，ADC2..ADC5 已完成同一 HRTIM 触发
 * 对应的样本转换。 */
void ADC_ControlSync_Enable(void)
{
  /* HAL_ADC_Start_DMA() 默认同时打开半传输和全传输中断；半传输不是完整样本。 */
  __HAL_DMA_DISABLE_IT(&hdma_adc1, DMA_IT_HT);

  /* 其余 DMA 通道继续搬运数据，但不再打断 CPU。 */
  __HAL_DMA_DISABLE_IT(&hdma_adc2, DMA_IT_HT | DMA_IT_TC);
  __HAL_DMA_DISABLE_IT(&hdma_adc3, DMA_IT_HT | DMA_IT_TC);
  __HAL_DMA_DISABLE_IT(&hdma_adc4, DMA_IT_HT | DMA_IT_TC);
  __HAL_DMA_DISABLE_IT(&hdma_adc5, DMA_IT_HT | DMA_IT_TC);

  /* ADC1 DMA 完成事件作为确定性的 20kHz 控制中断。 */
  HAL_NVIC_SetPriority(DMA1_Channel1_IRQn, 0, 0);
  HAL_NVIC_SetPriority(DMA1_Channel2_IRQn, 2, 0);
  HAL_NVIC_SetPriority(DMA1_Channel3_IRQn, 2, 0);
  HAL_NVIC_SetPriority(DMA1_Channel4_IRQn, 2, 0);
  HAL_NVIC_SetPriority(DMA1_Channel5_IRQn, 2, 0);
}

/* 规则组通道统一配置：单端、无硬件偏移 */
static void ADC_ConfigRegularChannel(ADC_HandleTypeDef *hadc,
                                     uint32_t channel,
                                     uint32_t rank,
                                     uint32_t sampling_time)
{
  ADC_ChannelConfTypeDef sConfig = {0};

  sConfig.Channel = channel;
  sConfig.Rank = rank;
  sConfig.SamplingTime = sampling_time;
  sConfig.SingleDiff = ADC_SINGLE_ENDED;
  sConfig.OffsetNumber = ADC_OFFSET_NONE;
  sConfig.Offset = 0;

  if (HAL_ADC_ConfigChannel(hadc, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
}

/*============================================================================
 * ADC1 初始化（扫描 3 通道 + DMA，HRTIM_TRG1 触发）
 *   rank1: IN3/PA2 相电压Ua   rank2: IN4/PA3 负载电流iLc
 *   rank3: IN1/PA0 源电流Isa
 *============================================================================*/
void MX_ADC1_Init(void)
{
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;   /* ADC时钟 = PCLK/4 */
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.GainCompensation = 0;
  hadc1.Init.ScanConvMode = ADC_SCAN_ENABLE;              /* 扫描整个规则组 */
  hadc1.Init.EOCSelection = ADC_EOC_SEQ_CONV;             /* 序列结束标志 */
  hadc1.Init.LowPowerAutoWait = DISABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;                /* 每次触发扫一轮 */
  hadc1.Init.NbrOfConversion = ADC1_BUFFER_SIZE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConv = ADC_EXTERNALTRIG_HRTIM_TRG1;  /* 与PWM同步 */
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_RISING;
  hadc1.Init.DMAContinuousRequests = ENABLE;              /* DMA 循环续传 */
  hadc1.Init.Overrun = ADC_OVR_DATA_PRESERVED;
  hadc1.Init.OversamplingMode = DISABLE;

  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  ADC_ConfigRegularChannel(&hadc1, ADC_CHANNEL_3, ADC_REGULAR_RANK_1, ADC_SAMPLETIME_47CYCLES_5);
  ADC_ConfigRegularChannel(&hadc1, ADC_CHANNEL_4, ADC_REGULAR_RANK_2, ADC_SAMPLETIME_47CYCLES_5);
  ADC_ConfigRegularChannel(&hadc1, ADC_CHANNEL_1, ADC_REGULAR_RANK_3, ADC_SAMPLETIME_24CYCLES_5);

  /* 上电自校准（消除内部失调），必须在使能/启动之前执行 */
  if (HAL_ADCEx_Calibration_Start(&hadc1, ADC_SINGLE_ENDED) != HAL_OK)
  {
    Error_Handler();
  }
}

/*============================================================================
 * ADC2 初始化（扫描 2 通道 + DMA，HRTIM_TRG1 触发）
 *   rank1: IN17/PA4 相电压Ub   rank2: IN12/PB2 源电流Isc
 *============================================================================*/
void MX_ADC2_Init(void)
{
  hadc2.Instance = ADC2;
  hadc2.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
  hadc2.Init.Resolution = ADC_RESOLUTION_12B;
  hadc2.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc2.Init.GainCompensation = 0;
  hadc2.Init.ScanConvMode = ADC_SCAN_ENABLE;
  hadc2.Init.EOCSelection = ADC_EOC_SEQ_CONV;
  hadc2.Init.LowPowerAutoWait = DISABLE;
  hadc2.Init.ContinuousConvMode = DISABLE;
  hadc2.Init.NbrOfConversion = ADC2_BUFFER_SIZE;
  hadc2.Init.DiscontinuousConvMode = DISABLE;
  hadc2.Init.ExternalTrigConv = ADC_EXTERNALTRIG_HRTIM_TRG1;
  hadc2.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_RISING;
  hadc2.Init.DMAContinuousRequests = ENABLE;
  hadc2.Init.Overrun = ADC_OVR_DATA_PRESERVED;

  if (HAL_ADC_Init(&hadc2) != HAL_OK)
  {
    Error_Handler();
  }

  ADC_ConfigRegularChannel(&hadc2, ADC_CHANNEL_17, ADC_REGULAR_RANK_1, ADC_SAMPLETIME_47CYCLES_5);
  ADC_ConfigRegularChannel(&hadc2, ADC_CHANNEL_12, ADC_REGULAR_RANK_2, ADC_SAMPLETIME_47CYCLES_5);

  if (HAL_ADCEx_Calibration_Start(&hadc2, ADC_SINGLE_ENDED) != HAL_OK)
  {
    Error_Handler();
  }
}

/*============================================================================
 * ADC3 初始化（扫描 3 通道 + DMA，HRTIM_TRG1 触发）
 *   rank1: IN2/PE9 相电压Uc   rank2: IN1/PB1 源电流Isb
 *   rank3: IN3/PE13 母线电压
 *============================================================================*/
void MX_ADC3_Init(void)
{
  hadc3.Instance = ADC3;
  hadc3.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
  hadc3.Init.Resolution = ADC_RESOLUTION_12B;
  hadc3.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc3.Init.GainCompensation = 0;
  hadc3.Init.ScanConvMode = ADC_SCAN_ENABLE;
  hadc3.Init.EOCSelection = ADC_EOC_SEQ_CONV;
  hadc3.Init.LowPowerAutoWait = DISABLE;
  hadc3.Init.ContinuousConvMode = DISABLE;
  hadc3.Init.NbrOfConversion = ADC3_BUFFER_SIZE;
  hadc3.Init.DiscontinuousConvMode = DISABLE;
  hadc3.Init.ExternalTrigConv = ADC_EXTERNALTRIG_HRTIM_TRG1;
  hadc3.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_RISING;
  hadc3.Init.DMAContinuousRequests = ENABLE;
  hadc3.Init.Overrun = ADC_OVR_DATA_PRESERVED;

  if (HAL_ADC_Init(&hadc3) != HAL_OK)
  {
    Error_Handler();
  }

  ADC_ConfigRegularChannel(&hadc3, ADC_CHANNEL_2, ADC_REGULAR_RANK_1, ADC_SAMPLETIME_24CYCLES_5);
  ADC_ConfigRegularChannel(&hadc3, ADC_CHANNEL_1, ADC_REGULAR_RANK_2, ADC_SAMPLETIME_24CYCLES_5);
  ADC_ConfigRegularChannel(&hadc3, ADC_CHANNEL_3, ADC_REGULAR_RANK_3, ADC_SAMPLETIME_47CYCLES_5);

  if (HAL_ADCEx_Calibration_Start(&hadc3, ADC_SINGLE_ENDED) != HAL_OK)
  {
    Error_Handler();
  }
}

/*============================================================================
 * ADC4 初始化（单通道 + DMA，HRTIM_TRG1 触发）
 *   rank1: IN1/PE14 负载电流iLa
 *============================================================================*/
void MX_ADC4_Init(void)
{
  hadc4.Instance = ADC4;
  hadc4.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
  hadc4.Init.Resolution = ADC_RESOLUTION_12B;
  hadc4.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc4.Init.GainCompensation = 0;
  hadc4.Init.ScanConvMode = ADC_SCAN_DISABLE;
  hadc4.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  hadc4.Init.LowPowerAutoWait = DISABLE;
  hadc4.Init.ContinuousConvMode = DISABLE;
  hadc4.Init.NbrOfConversion = ADC4_BUFFER_SIZE;
  hadc4.Init.DiscontinuousConvMode = DISABLE;
  hadc4.Init.ExternalTrigConv = ADC_EXTERNALTRIG_HRTIM_TRG1;
  hadc4.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_RISING;
  hadc4.Init.DMAContinuousRequests = ENABLE;
  hadc4.Init.Overrun = ADC_OVR_DATA_PRESERVED;

  if (HAL_ADC_Init(&hadc4) != HAL_OK)
  {
    Error_Handler();
  }

  ADC_ConfigRegularChannel(&hadc4, ADC_CHANNEL_1, ADC_REGULAR_RANK_1, ADC_SAMPLETIME_24CYCLES_5);

  if (HAL_ADCEx_Calibration_Start(&hadc4, ADC_SINGLE_ENDED) != HAL_OK)
  {
    Error_Handler();
  }
}

/*============================================================================
 * ADC5 初始化（单通道 + DMA，HRTIM_TRG1 触发）
 *   rank1: IN6/PE8 负载电流iLb
 *   注：源工程 ADC5 用软件触发+16倍过采样做高精度慢通道；本工程 ADC5
 *   在 20kHz 同步环内，过采样 16 次会超出 50us 周期预算，故不移植。
 *============================================================================*/
void MX_ADC5_Init(void)
{
  hadc5.Instance = ADC5;
  hadc5.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
  hadc5.Init.Resolution = ADC_RESOLUTION_12B;
  hadc5.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc5.Init.GainCompensation = 0;
  hadc5.Init.ScanConvMode = ADC_SCAN_DISABLE;
  hadc5.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  hadc5.Init.LowPowerAutoWait = DISABLE;
  hadc5.Init.ContinuousConvMode = DISABLE;
  hadc5.Init.NbrOfConversion = ADC5_BUFFER_SIZE;
  hadc5.Init.DiscontinuousConvMode = DISABLE;
  hadc5.Init.ExternalTrigConv = ADC_EXTERNALTRIG_HRTIM_TRG1;
  hadc5.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_RISING;
  hadc5.Init.DMAContinuousRequests = ENABLE;
  hadc5.Init.Overrun = ADC_OVR_DATA_PRESERVED;
  hadc5.Init.OversamplingMode = DISABLE;

  if (HAL_ADC_Init(&hadc5) != HAL_OK)
  {
    Error_Handler();
  }

  ADC_ConfigRegularChannel(&hadc5, ADC_CHANNEL_6, ADC_REGULAR_RANK_1, ADC_SAMPLETIME_24CYCLES_5);

  if (HAL_ADCEx_Calibration_Start(&hadc5, ADC_SINGLE_ENDED) != HAL_OK)
  {
    Error_Handler();
  }
}

/*============================================================================
 * DMA 中断服务（ADC1..ADC5 -> DMA1_Channel1..5）
 *============================================================================*/
void DMA1_Channel1_IRQHandler(void)
{
  HAL_DMA_IRQHandler(&hdma_adc1);
}

void DMA1_Channel2_IRQHandler(void)
{
  HAL_DMA_IRQHandler(&hdma_adc2);
}

void DMA1_Channel3_IRQHandler(void)
{
  HAL_DMA_IRQHandler(&hdma_adc3);
}

void DMA1_Channel4_IRQHandler(void)
{
  HAL_DMA_IRQHandler(&hdma_adc4);
}

void DMA1_Channel5_IRQHandler(void)
{
  HAL_DMA_IRQHandler(&hdma_adc5);
}

/*============================================================================
 * MSP 初始化/反初始化（GPIO 模拟态 + 外设时钟 + DMA 绑定）
 *============================================================================*/
void HAL_ADC_MspInit(ADC_HandleTypeDef* adcHandle)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  if (adcHandle->Instance == ADC1)
  {
    ADC12_PeriphClockConfig();

    /* PA2=IN3(Ua)  PA3=IN4(iLc)  PA0=IN1(Isa) */
    __HAL_RCC_GPIOA_CLK_ENABLE();
    GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_2 | GPIO_PIN_3;
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    ADC_DMA_Config(adcHandle, &hdma_adc1, DMA1_Channel1, DMA_REQUEST_ADC1, DMA1_Channel1_IRQn);
  }
  else if (adcHandle->Instance == ADC2)
  {
    ADC12_PeriphClockConfig();

    /* PA4=IN17(Ub)  PB2=IN12(Isc) */
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    GPIO_InitStruct.Pin = GPIO_PIN_4;
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = GPIO_PIN_2;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    ADC_DMA_Config(adcHandle, &hdma_adc2, DMA1_Channel2, DMA_REQUEST_ADC2, DMA1_Channel2_IRQn);
  }
  else if (adcHandle->Instance == ADC3)
  {
    ADC345_PeriphClockConfig();

    /* PE9=IN2(Uc)  PB1=IN1(Isb)  PE13=IN3(VBUS) */
    __HAL_RCC_GPIOE_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    GPIO_InitStruct.Pin = GPIO_PIN_9 | GPIO_PIN_13;
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = GPIO_PIN_1;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    ADC_DMA_Config(adcHandle, &hdma_adc3, DMA1_Channel3, DMA_REQUEST_ADC3, DMA1_Channel3_IRQn);
  }
  else if (adcHandle->Instance == ADC4)
  {
    ADC345_PeriphClockConfig();

    /* PE14=IN1(iLa) */
    __HAL_RCC_GPIOE_CLK_ENABLE();
    GPIO_InitStruct.Pin = GPIO_PIN_14;
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

    ADC_DMA_Config(adcHandle, &hdma_adc4, DMA1_Channel4, DMA_REQUEST_ADC4, DMA1_Channel4_IRQn);
  }
  else if (adcHandle->Instance == ADC5)
  {
    ADC345_PeriphClockConfig();

    /* PE8=IN6(iLb) */
    __HAL_RCC_GPIOE_CLK_ENABLE();
    GPIO_InitStruct.Pin = GPIO_PIN_8;
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

    ADC_DMA_Config(adcHandle, &hdma_adc5, DMA1_Channel5, DMA_REQUEST_ADC5, DMA1_Channel5_IRQn);
  }
}

void HAL_ADC_MspDeInit(ADC_HandleTypeDef* adcHandle)
{
  if (adcHandle->Instance == ADC1)
  {
    if (adcHandle->DMA_Handle != NULL)
    {
      HAL_DMA_DeInit(adcHandle->DMA_Handle);
    }
    HAL_NVIC_DisableIRQ(DMA1_Channel1_IRQn);
    HAL_GPIO_DeInit(GPIOA, GPIO_PIN_0 | GPIO_PIN_2 | GPIO_PIN_3);

    if (HAL_RCC_ADC12_CLK_ENABLED > 0U)
    {
      HAL_RCC_ADC12_CLK_ENABLED--;
      if (HAL_RCC_ADC12_CLK_ENABLED == 0U)
      {
        __HAL_RCC_ADC12_CLK_DISABLE();
      }
    }
  }
  else if (adcHandle->Instance == ADC2)
  {
    if (adcHandle->DMA_Handle != NULL)
    {
      HAL_DMA_DeInit(adcHandle->DMA_Handle);
    }
    HAL_NVIC_DisableIRQ(DMA1_Channel2_IRQn);
    HAL_GPIO_DeInit(GPIOA, GPIO_PIN_4);
    HAL_GPIO_DeInit(GPIOB, GPIO_PIN_2);

    if (HAL_RCC_ADC12_CLK_ENABLED > 0U)
    {
      HAL_RCC_ADC12_CLK_ENABLED--;
      if (HAL_RCC_ADC12_CLK_ENABLED == 0U)
      {
        __HAL_RCC_ADC12_CLK_DISABLE();
      }
    }
  }
  else if (adcHandle->Instance == ADC3)
  {
    if (adcHandle->DMA_Handle != NULL)
    {
      HAL_DMA_DeInit(adcHandle->DMA_Handle);
    }
    HAL_NVIC_DisableIRQ(DMA1_Channel3_IRQn);
    HAL_GPIO_DeInit(GPIOE, GPIO_PIN_9 | GPIO_PIN_13);
    HAL_GPIO_DeInit(GPIOB, GPIO_PIN_1);

    if (HAL_RCC_ADC345_CLK_ENABLED > 0U)
    {
      HAL_RCC_ADC345_CLK_ENABLED--;
      if (HAL_RCC_ADC345_CLK_ENABLED == 0U)
      {
        __HAL_RCC_ADC345_CLK_DISABLE();
      }
    }
  }
  else if (adcHandle->Instance == ADC4)
  {
    if (adcHandle->DMA_Handle != NULL)
    {
      HAL_DMA_DeInit(adcHandle->DMA_Handle);
    }
    HAL_NVIC_DisableIRQ(DMA1_Channel4_IRQn);
    HAL_GPIO_DeInit(GPIOE, GPIO_PIN_14);

    if (HAL_RCC_ADC345_CLK_ENABLED > 0U)
    {
      HAL_RCC_ADC345_CLK_ENABLED--;
      if (HAL_RCC_ADC345_CLK_ENABLED == 0U)
      {
        __HAL_RCC_ADC345_CLK_DISABLE();
      }
    }
  }
  else if (adcHandle->Instance == ADC5)
  {
    if (adcHandle->DMA_Handle != NULL)
    {
      HAL_DMA_DeInit(adcHandle->DMA_Handle);
    }
    HAL_NVIC_DisableIRQ(DMA1_Channel5_IRQn);
    HAL_GPIO_DeInit(GPIOE, GPIO_PIN_8);

    if (HAL_RCC_ADC345_CLK_ENABLED > 0U)
    {
      HAL_RCC_ADC345_CLK_ENABLED--;
      if (HAL_RCC_ADC345_CLK_ENABLED == 0U)
      {
        __HAL_RCC_ADC345_CLK_DISABLE();
      }
    }
  }
}

/*============================================================================
 * 上电映射自检：核对索引宏、句柄配置与本文件的 rank 配置是否一致。
 * 返回 0 表示映射被改乱（此时任何采样数据都不可信，必须停机检查）。
 *============================================================================*/
uint8_t ADC_TestMapping(void)
{
  if ((ADC_TOTAL_SAMPLE_COUNT != 10U) ||
      (ADC1_BUFFER_SIZE != 3U) ||
      (ADC2_BUFFER_SIZE != 2U) ||
      (ADC3_BUFFER_SIZE != 3U) ||
      (ADC4_BUFFER_SIZE != 1U) ||
      (ADC5_BUFFER_SIZE != 1U))
  {
    return 0U;
  }

  if ((ADC1_UA_INDEX != 0U) ||
      (ADC1_ILC_INDEX != 1U) ||
      (ADC1_ISA_INDEX != 2U) ||
      (ADC2_UB_INDEX != 0U) ||
      (ADC2_ISC_INDEX != 1U) ||
      (ADC3_UC_INDEX != 0U) ||
      (ADC3_ISB_INDEX != 1U) ||
      (ADC3_VBUS_INDEX != 2U) ||
      (ADC4_ILA_INDEX != 0U) ||
      (ADC5_ILB_INDEX != 0U))
  {
    return 0U;
  }

  if ((hadc1.Instance != ADC1) ||
      (hadc2.Instance != ADC2) ||
      (hadc3.Instance != ADC3) ||
      (hadc4.Instance != ADC4) ||
      (hadc5.Instance != ADC5))
  {
    return 0U;
  }

  if ((hadc1.Init.NbrOfConversion != ADC1_BUFFER_SIZE) ||
      (hadc2.Init.NbrOfConversion != ADC2_BUFFER_SIZE) ||
      (hadc3.Init.NbrOfConversion != ADC3_BUFFER_SIZE) ||
      (hadc4.Init.NbrOfConversion != ADC4_BUFFER_SIZE) ||
      (hadc5.Init.NbrOfConversion != ADC5_BUFFER_SIZE))
  {
    return 0U;
  }

  /* 直接读取规则序列寄存器，确认实际 rank/channel 没有被其他初始化覆盖。
     SQR1.L 的编码为“转换数减一”。 */
  if ((((ADC1->SQR1 & ADC_SQR1_L_Msk) >> ADC_SQR1_L_Pos) != (ADC1_BUFFER_SIZE - 1U)) ||
      (((ADC2->SQR1 & ADC_SQR1_L_Msk) >> ADC_SQR1_L_Pos) != (ADC2_BUFFER_SIZE - 1U)) ||
      (((ADC3->SQR1 & ADC_SQR1_L_Msk) >> ADC_SQR1_L_Pos) != (ADC3_BUFFER_SIZE - 1U)) ||
      (((ADC4->SQR1 & ADC_SQR1_L_Msk) >> ADC_SQR1_L_Pos) != (ADC4_BUFFER_SIZE - 1U)) ||
      (((ADC5->SQR1 & ADC_SQR1_L_Msk) >> ADC_SQR1_L_Pos) != (ADC5_BUFFER_SIZE - 1U)))
  {
    return 0U;
  }

  if ((((ADC1->SQR1 & ADC_SQR1_SQ1_Msk) >> ADC_SQR1_SQ1_Pos) !=
       __HAL_ADC_CHANNEL_TO_DECIMAL_NB(ADC_CHANNEL_3)) ||
      (((ADC1->SQR1 & ADC_SQR1_SQ2_Msk) >> ADC_SQR1_SQ2_Pos) !=
       __HAL_ADC_CHANNEL_TO_DECIMAL_NB(ADC_CHANNEL_4)) ||
      (((ADC1->SQR1 & ADC_SQR1_SQ3_Msk) >> ADC_SQR1_SQ3_Pos) !=
       __HAL_ADC_CHANNEL_TO_DECIMAL_NB(ADC_CHANNEL_1)) ||
      (((ADC2->SQR1 & ADC_SQR1_SQ1_Msk) >> ADC_SQR1_SQ1_Pos) !=
       __HAL_ADC_CHANNEL_TO_DECIMAL_NB(ADC_CHANNEL_17)) ||
      (((ADC2->SQR1 & ADC_SQR1_SQ2_Msk) >> ADC_SQR1_SQ2_Pos) !=
       __HAL_ADC_CHANNEL_TO_DECIMAL_NB(ADC_CHANNEL_12)) ||
      (((ADC3->SQR1 & ADC_SQR1_SQ1_Msk) >> ADC_SQR1_SQ1_Pos) !=
       __HAL_ADC_CHANNEL_TO_DECIMAL_NB(ADC_CHANNEL_2)) ||
      (((ADC3->SQR1 & ADC_SQR1_SQ2_Msk) >> ADC_SQR1_SQ2_Pos) !=
       __HAL_ADC_CHANNEL_TO_DECIMAL_NB(ADC_CHANNEL_1)) ||
      (((ADC3->SQR1 & ADC_SQR1_SQ3_Msk) >> ADC_SQR1_SQ3_Pos) !=
       __HAL_ADC_CHANNEL_TO_DECIMAL_NB(ADC_CHANNEL_3)) ||
      (((ADC4->SQR1 & ADC_SQR1_SQ1_Msk) >> ADC_SQR1_SQ1_Pos) !=
       __HAL_ADC_CHANNEL_TO_DECIMAL_NB(ADC_CHANNEL_1)) ||
      (((ADC5->SQR1 & ADC_SQR1_SQ1_Msk) >> ADC_SQR1_SQ1_Pos) !=
       __HAL_ADC_CHANNEL_TO_DECIMAL_NB(ADC_CHANNEL_6)))
  {
    return 0U;
  }

  if ((hadc1.Init.ScanConvMode != ADC_SCAN_ENABLE) ||
      (hadc2.Init.ScanConvMode != ADC_SCAN_ENABLE) ||
      (hadc3.Init.ScanConvMode != ADC_SCAN_ENABLE) ||
      (hadc4.Init.ScanConvMode != ADC_SCAN_DISABLE) ||
      (hadc5.Init.ScanConvMode != ADC_SCAN_DISABLE))
  {
    return 0U;
  }

  if ((hadc1.Init.EOCSelection != ADC_EOC_SEQ_CONV) ||
      (hadc2.Init.EOCSelection != ADC_EOC_SEQ_CONV) ||
      (hadc3.Init.EOCSelection != ADC_EOC_SEQ_CONV) ||
      (hadc4.Init.EOCSelection != ADC_EOC_SINGLE_CONV) ||
      (hadc5.Init.EOCSelection != ADC_EOC_SINGLE_CONV))
  {
    return 0U;
  }

  if ((hadc1.Init.ExternalTrigConv != ADC_EXTERNALTRIG_HRTIM_TRG1) ||
      (hadc2.Init.ExternalTrigConv != ADC_EXTERNALTRIG_HRTIM_TRG1) ||
      (hadc3.Init.ExternalTrigConv != ADC_EXTERNALTRIG_HRTIM_TRG1) ||
      (hadc4.Init.ExternalTrigConv != ADC_EXTERNALTRIG_HRTIM_TRG1) ||
      (hadc5.Init.ExternalTrigConv != ADC_EXTERNALTRIG_HRTIM_TRG1))
  {
    return 0U;
  }

  if ((hadc1.DMA_Handle != &hdma_adc1) ||
      (hadc2.DMA_Handle != &hdma_adc2) ||
      (hadc3.DMA_Handle != &hdma_adc3) ||
      (hadc4.DMA_Handle != &hdma_adc4) ||
      (hadc5.DMA_Handle != &hdma_adc5))
  {
    return 0U;
  }

  return 1U;
}

/*============================================================================
 * 单通道偏置自动校准（可复用原语，移植自 2024省赛A题 ACAC 工程）
 *
 * 用法：传入某一路 ADC 的 DMA 缓冲元素地址 + 偏置输出地址，其余全自动：
 *  - 采样数自动凑整为整数个工频周期 × 整数个通道采样数（针对 50Hz），
 *    交流分量在整周期均值中抵消，只留直流偏置——带电也能标定；
 *  - 真实波形自动分类：静态通道（波动小）直接取均值；
 *    大波动通道（正在采交流）只要不削顶，均值仍是准确偏置；
 *  - 带重试；彻底失败时 *offset_out 回落默认值 2048。
 *
 * 前提：该 ADC 已由 HRTIM 触发且 DMA 循环搬运（缓冲在持续刷新）。
 *============================================================================*/
HAL_StatusTypeDef ADC_CalibrateChannelOffset(volatile const uint32_t *sample,
                                             uint16_t *offset_out)
{
  uint32_t attempt;

  if ((sample == NULL) || (offset_out == NULL))
  {
    return HAL_ERROR;
  }
  *offset_out = ADC_OFFSET_DEFAULT_COUNTS;

  for (attempt = 0U; attempt < ADC_CAL_RETRY_COUNT; attempt++)
  {
    uint32_t sum = 0U;
    uint32_t vmin = ADC_12BIT_MASK;
    uint32_t vmax = 0U;
    uint32_t n = ADC_OFFSET_SAMPLE_COUNT;
    uint32_t per_cycle, rem, i, avg, span, next_tick;

    /* 采样数向上凑到整数个工频周期：256点@1ms → 260点 = 13个周期 */
    per_cycle = ADC_CAL_LINE_PERIOD_MS / ADC_OFFSET_SAMPLE_INTERVAL_MS;
    rem = n % per_cycle;
    if (rem != 0U) { n += (per_cycle - rem); }

    HAL_Delay(ADC_OFFSET_SETTLE_TIME_MS);

    /* 用 systick 绝对节拍采样，避免 HAL_Delay 累计误差破坏整周期对齐 */
    next_tick = HAL_GetTick();
    for (i = 0U; i < n; i++)
    {
      uint32_t raw;
      next_tick += ADC_OFFSET_SAMPLE_INTERVAL_MS;
      while ((int32_t)(HAL_GetTick() - next_tick) < 0) { /* 等待节拍 */ }

      raw = (*sample) & ADC_12BIT_MASK;
      sum += raw;
      if (raw < vmin) { vmin = raw; }
      if (raw > vmax) { vmax = raw; }
    }

    avg  = (sum + (n / 2U)) / n;
    span = vmax - vmin;

    /* 判定1：偏置均值必须落在合法窗内 */
    if ((avg < ADC_OFFSET_VALID_MIN_COUNTS) ||
        (avg > ADC_OFFSET_VALID_MAX_COUNTS))
    {
      continue;
    }

    /* 判定2：真实波形自动分类。大波动时只要未削顶，
       整周期均值仍是准确偏置；削顶说明量程被打穿 → 重试 */
    if (span > ADC_OFFSET_MAX_SPAN_COUNTS)
    {
      if ((vmin <= ADC_CAL_CLIP_GUARD) ||
          (vmax >= (ADC_12BIT_MASK - ADC_CAL_CLIP_GUARD)))
      {
        continue;
      }
    }

    *offset_out = (uint16_t)avg;
    return HAL_OK;
  }

  return HAL_ERROR;
}

/*============================================================================
 * 板级偏置校准：逐路调用单通道原样函数（结构与源工程 Board_CalibrateAdcOffsets
 * 完全相同，只是通道数从 3 路扩到本工程的 9 路）。
 * 每路约 0.31s（50ms 静置 + 260 点×1ms 采样），九路全校约 2.8s；
 * 不需要校准的通道直接删掉对应行即可。失败的通道保持默认值 2048，
 * 并在 adc_offset_fail_mask 中置位（位定义见 adc.h）。
 *============================================================================*/
HAL_StatusTypeDef Board_CalibrateAdcOffsets(void)
{
  adc_offset_fail_mask = 0U;

  /* 相电压 */
  if (ADC_CalibrateChannelOffset(&ADC1_Data[ADC1_UA_INDEX],  &adc_offset_Ua)  != HAL_OK) { adc_offset_fail_mask |= (1UL << 0); }
  if (ADC_CalibrateChannelOffset(&ADC2_Data[ADC2_UB_INDEX],  &adc_offset_Ub)  != HAL_OK) { adc_offset_fail_mask |= (1UL << 1); }
  if (ADC_CalibrateChannelOffset(&ADC3_Data[ADC3_UC_INDEX],  &adc_offset_Uc)  != HAL_OK) { adc_offset_fail_mask |= (1UL << 2); }

  /* 负载电流 */
  if (ADC_CalibrateChannelOffset(&ADC4_Data[ADC4_ILA_INDEX], &adc_offset_ILa) != HAL_OK) { adc_offset_fail_mask |= (1UL << 3); }
  if (ADC_CalibrateChannelOffset(&ADC5_Data[ADC5_ILB_INDEX], &adc_offset_ILb) != HAL_OK) { adc_offset_fail_mask |= (1UL << 4); }
  if (ADC_CalibrateChannelOffset(&ADC1_Data[ADC1_ILC_INDEX], &adc_offset_ILc) != HAL_OK) { adc_offset_fail_mask |= (1UL << 5); }

  /* 源电流 */
  if (ADC_CalibrateChannelOffset(&ADC1_Data[ADC1_ISA_INDEX], &adc_offset_ISa) != HAL_OK) { adc_offset_fail_mask |= (1UL << 6); }
  if (ADC_CalibrateChannelOffset(&ADC3_Data[ADC3_ISB_INDEX], &adc_offset_ISb) != HAL_OK) { adc_offset_fail_mask |= (1UL << 7); }
  if (ADC_CalibrateChannelOffset(&ADC2_Data[ADC2_ISC_INDEX], &adc_offset_ISc) != HAL_OK) { adc_offset_fail_mask |= (1UL << 8); }

  adc_offset_calibration_ok = (adc_offset_fail_mask == 0U) ? 1U : 0U;
  return (adc_offset_calibration_ok != 0U) ? HAL_OK : HAL_ERROR;
}
