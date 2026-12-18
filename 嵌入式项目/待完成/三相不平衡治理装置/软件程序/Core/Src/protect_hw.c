/* 硬件逐周期过流保护。保护链路见 protect_hw.h。 */
#include "main.h"         /* hhrtim1（经由 hrtim_spwm.h）+ Error_Handler */
#include "protect_hw.h"

COMP_HandleTypeDef hcomp4;
DAC_HandleTypeDef  hdac3;

/* 阈值电流 [A] -> DAC3 12 位码值（右对齐）。 */
static uint32_t HW_OCP_DacCode(float amps)
{
    float v = HW_OCP_VMID + amps * HW_OCP_VOLT_PER_AMP;
    if (v > HW_OCP_VREF) v = HW_OCP_VREF;
    if (v < 0.0f)        v = 0.0f;

    int32_t code = (int32_t)((v / HW_OCP_VREF) * 4095.0f + 0.5f);
    if (code > 4095) code = 4095;
    if (code < 0)    code = 0;
    return (uint32_t)code;
}

void HW_OCP_SetTripCurrent(float amps)
{
    HAL_DAC_SetValue(&hdac3, DAC_CHANNEL_2, DAC_ALIGN_12B_R, HW_OCP_DacCode(amps));
}

/* DAC3 通道 2：仅供内部使用的 DAC，馈入 COMP4 反相输入端作为跳闸阈值。 */
static void HW_OCP_DAC3_Init(void)
{
    DAC_ChannelConfTypeDef sConfig = {0};

    __HAL_RCC_DAC3_CLK_ENABLE();

    hdac3.Instance = DAC3;
    if (HAL_DAC_Init(&hdac3) != HAL_OK) { Error_Handler(); }

    sConfig.DAC_HighFrequency           = DAC_HIGH_FREQUENCY_INTERFACE_MODE_AUTOMATIC;
    sConfig.DAC_DMADoubleDataMode       = DISABLE;
    sConfig.DAC_SignedFormat            = DISABLE;
    sConfig.DAC_SampleAndHold           = DAC_SAMPLEANDHOLD_DISABLE;
    sConfig.DAC_Trigger                 = DAC_TRIGGER_NONE;
    sConfig.DAC_Trigger2                = DAC_TRIGGER_NONE;
    sConfig.DAC_OutputBuffer            = DAC_OUTPUTBUFFER_DISABLE;     /* DAC3 没有输出引脚 */
    sConfig.DAC_ConnectOnChipPeripheral = DAC_CHIPCONNECT_INTERNAL;     /* 内部布线连接到 COMP4 */
    sConfig.DAC_UserTrimming            = DAC_TRIMMING_FACTORY;
    if (HAL_DAC_ConfigChannel(&hdac3, &sConfig, DAC_CHANNEL_2) != HAL_OK) { Error_Handler(); }

    HAL_DAC_SetValue(&hdac3, DAC_CHANNEL_2, DAC_ALIGN_12B_R, HW_OCP_DacCode(HW_OCP_TRIP_A));
    HAL_DAC_Start(&hdac3, DAC_CHANNEL_2);
}

/* COMP4：+ 端 = PE7（飞线引入的相电流），- 端 = DAC3_CH2 阈值。过流时输出为高。 */
static void HW_OCP_COMP4_Init(void)
{
    GPIO_InitTypeDef gpio = {0};

    __HAL_RCC_GPIOE_CLK_ENABLE();
    gpio.Pin  = GPIO_PIN_7;                 /* PE7 = COMP4_INP (IO2) */
    gpio.Mode = GPIO_MODE_ANALOG;
    gpio.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOE, &gpio);

    hcomp4.Instance         = COMP4;
    hcomp4.Init.InputPlus   = COMP_INPUT_PLUS_IO2;          /* PE7 */
    hcomp4.Init.InputMinus  = COMP_INPUT_MINUS_DAC3_CH2;    /* 内部阈值 */
    hcomp4.Init.Hysteresis  = COMP_HYSTERESIS_40MV;         /* 抑制传感器噪声 */
    hcomp4.Init.OutputPol   = COMP_OUTPUTPOL_NONINVERTED;   /* 采样值 > 阈值时输出高 */
    hcomp4.Init.BlankingSrce = COMP_BLANKINGSRC_NONE;
    hcomp4.Init.TriggerMode = COMP_TRIGGERMODE_NONE;        /* 不使用 EXTI；由 HRTIM 内部直接使用 */
    if (HAL_COMP_Init(&hcomp4) != HAL_OK) { Error_Handler(); }

    HAL_COMP_Start(&hcomp4);
}

/* HRTIM FLT2 内部源 = COMP4（FLT1=COMP2，FLT2=COMP4，FLT3=COMP6 ...）。 */
static void HW_OCP_HRTIM_Fault_Init(void)
{
    HRTIM_FaultCfgTypeDef f = {0};

    HAL_HRTIM_FaultPrescalerConfig(&hhrtim1, HRTIM_FAULTPRESCALER_DIV8);   /* fFLTS = fHRTIM/8 */

    f.Source   = HRTIM_FAULTSOURCE_INTERNAL;   /* FLT2 <- COMP4 输出 */
    f.Polarity = HRTIM_FAULTPOLARITY_HIGH;     /* COMP4 输出为高时触发跳闸 */
    f.Filter   = HRTIM_FAULTFILTER_4;          /* 短数字滤波以抑制毛刺 */
    f.Lock     = HRTIM_FAULTLOCK_READWRITE;
    if (HAL_HRTIM_FaultConfig(&hhrtim1, HRTIM_FAULT_2, &f) != HAL_OK) { Error_Handler(); }

    HAL_HRTIM_FaultModeCtl(&hhrtim1, HRTIM_FAULT_2, HRTIM_FAULTMODECTL_ENABLED);
}

void HW_OCP_Init(void)
{
    HW_OCP_DAC3_Init();          /* 先配置阈值 ... */
    HW_OCP_COMP4_Init();         /* ... 再配置读取该阈值的比较器 ... */
    HW_OCP_HRTIM_Fault_Init();   /* ... 最后使能 HRTIM 故障通路 */
}

uint8_t HW_OCP_Tripped(void)
{
    return (HRTIM1->sCommonRegs.ISR & HRTIM_ISR_FLT2) ? 1u : 0u;
}
