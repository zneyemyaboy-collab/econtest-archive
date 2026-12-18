#include "main.h"
#include "adc.h"             /* Board_CalibrateAdcOffsets / adc_offset_calibration_ok / UI_SENSE_READY */
#include "acac_droop.h"      /* ACAC_DroopClamp / ACAC_DroopBranch2VirtualResistance / K比例宏 */
#include "acac_oled_ui.h"
#include "OLED.h"
#include <math.h>

/***************************函数声明*****************************/
void System_Init(void);
void SystemClock_Config(void);
void Display_Show(void);
static void CurrentRatio_Set(float32_t ratio);

/***************************变量定义*****************************/
volatile uint16_t Mode = 0;          /* ISR的fault分支会写它，必须volatile */
uint16_t Key_val = 0;

float Uref = 3.3f/4095;
float Iref = 3.3f/4095;
float Kuo = 40/16.14f* 17.4f/18.14f*18.27f/18.07f*17.93f;        /* 输出电压端到端标定系数（板2健康基准≈43） */
float Kui = 40/16.14f* 17.4f;        /* 输入电压占位值：ADC2/PA4硬件就绪后单独标定 */
float Ki2 = 40/2.72f * 1.157f/0.9f*1.721f/2.21f * 1.139f;

float32_t duty = 0.5f;
float32_t droop_voltage_ref = 0.0f;
volatile float32_t current_ratio_k   = ACAC_CURRENT_RATIO_DEFAULT;
volatile float32_t branch2_virtual_r = ACAC_DROOP_DEFAULT_VIRTUAL_R * ACAC_CURRENT_RATIO_DEFAULT;

#define ADC_BUFFER_SIZE 1
uint32_t ADC1_Data[ADC_BUFFER_SIZE] = {0};
uint32_t ADC2_Data[ADC_BUFFER_SIZE] = {0};
uint32_t ADC3_Data[ADC_BUFFER_SIZE] = {0};
uint32_t ADC4_Data[ADC_BUFFER_SIZE] = {0};

float32_t uo = 0, uo_rms = 0, ui = 0, ui_rms = 0, uo_target = 30.0f;
float32_t I2 = 0, I2_rms = 0;

/* ---- 20ms控制律内部状态 ---- */
static float32_t sum_uu = 0, sum_ii = 0, sum_gg = 0;
static uint16_t  rms_n = 0;
static uint8_t   ctrl_flag = 0;
static volatile uint8_t fault = 0;   /* 主循环清、ISR置，必须volatile */
static float32_t ref_ramp = 0, duty_trim = 0, droop_slew = 0;

/* Mode3下KEY1/KEY5的调节对象：
 * 1 = 微调电压(0.05V细步进，并联预同步与在线校零环流专用)
 * 0 = 调电流比K(发挥部分)          —— KEY2在Mode3内切换 */
static uint8_t m3_adjust_voltage = 1;

#define TARGET_STEP_COARSE  0.5f
#define TARGET_STEP_FINE    0.05f
#define TARGET_MIN          0.5f
#define TARGET_MAX          35.0f

/***************************主函数区*****************************/
int main(void)
{
    System_Init();

    MX_CORDIC_Init();
    GPIO_Test_Init();

    while (1)
    {
        Key_val = KEY_Scan(1);

        if (Key_val == KEY1_PRES)
        {
            if ((Mode == 3) && (m3_adjust_voltage == 0U))
            {
                CurrentRatio_Set(current_ratio_k + ACAC_CURRENT_RATIO_STEP);
            }
            else
            {
                float32_t step = (Mode == 3) ? TARGET_STEP_FINE : TARGET_STEP_COARSE;
                uo_target = ACAC_DroopClamp(uo_target + step, TARGET_MIN, TARGET_MAX);
            }
        }
        else if (Key_val == KEY5_PRES)
        {
            if ((Mode == 3) && (m3_adjust_voltage == 0U))
            {
                CurrentRatio_Set(current_ratio_k - ACAC_CURRENT_RATIO_STEP);
            }
            else
            {
                float32_t step = (Mode == 3) ? TARGET_STEP_FINE : TARGET_STEP_COARSE;
                uo_target = ACAC_DroopClamp(uo_target - step, TARGET_MIN, TARGET_MAX);
            }
        }
        else if (Key_val == KEY2_PRES)
        {
            if (Mode == 0)
            {
                (void)Board_CalibrateAdcOffsets();      /* 封波静默时才允许重校准 */
            }
            else if (Mode == 3)
            {
                m3_adjust_voltage = (m3_adjust_voltage == 0U) ? 1U : 0U;
            }
        }
        else if ((Key_val == KEY3_PRES) && (Mode < 3) && (fault == 0U))
        {
            if ((Mode >= 1) && (adc_offset_calibration_ok == 0U))
            {
                /* 偏置未校准成功：拒绝进入闭环（偏置误差会直接混进RMS）。
                 * OLED上 C:0 即此原因，回Mode0按KEY2重校。 */
            }
            else
            {
                Mode++;
                if (Mode >= 2)                          /* 进闭环：控制状态无扰预置 */
                {
                    ref_ramp   = uo_rms;
                    duty       = uo_rms / 36.0f;        /* duty预置到当前工作点 */
                    if      (duty < 0.02f) { duty = 0.02f; }
                    else if (duty > 0.98f) { duty = 0.98f; }
                    duty_trim  = 0.0f;
                    droop_slew = 0.0f;
                }
                /* 注意：不要在这里Stop输出——旧代码Mode3入口的两句Stop
                 * 在新架构(ISR只刷CMP不再Start)下会把输出永久杀死。 */
                HAL_HRTIM_WaveformOutputStart(&hhrtim1,
                    HRTIM_OUTPUT_TA1|HRTIM_OUTPUT_TA2|HRTIM_OUTPUT_TD1|HRTIM_OUTPUT_TD2);
            }
        }
        else if (Key_val == KEY4_PRES)
        {
            if (Mode > 0) { Mode--; }
            fault = 0;                                  /* 无条件清除：跳闸后Mode已被ISR清0 */
            HAL_HRTIM_WaveformOutputStop(&hhrtim1,
                HRTIM_OUTPUT_TA1|HRTIM_OUTPUT_TA2|HRTIM_OUTPUT_TD1|HRTIM_OUTPUT_TD2);
        }

        Display_Show();
    }
}

static void CurrentRatio_Set(float32_t ratio)
{
    float32_t clamped_ratio = ACAC_DroopClamp(ratio,
                                              ACAC_CURRENT_RATIO_MIN,
                                              ACAC_CURRENT_RATIO_MAX);

    branch2_virtual_r = ACAC_DroopBranch2VirtualResistance(
                            ACAC_DROOP_DEFAULT_VIRTUAL_R,
                            clamped_ratio);
    current_ratio_k = clamped_ratio;
}

void Display_Show(void)
{
    static uint32_t last_update = 0U;
    uint32_t now = HAL_GetTick();

    if ((now - last_update) < ACAC_OLED_REFRESH_MS) {
        return;
    }
    last_update = now;

    OLED_Clear();
    OLED_Printf(0, ACAC_OLED_LINE_Y(0), OLED_6X8, "Uo:%.2f Uc:%.2f", uo_rms, droop_voltage_ref);
    OLED_Printf(0, ACAC_OLED_LINE_Y(2), OLED_6X8, "I2:%.2f K:%.2f", I2_rms, current_ratio_k);
    OLED_Printf(0, ACAC_OLED_LINE_Y(4), OLED_6X8, "Set:%.2f Rv:%.2f", uo_target, branch2_virtual_r);

	OLED_Printf(0, ACAC_OLED_LINE_Y(6), OLED_6X8, "M:%u F:%u C:%u/%X %c",
            Mode, fault, adc_offset_calibration_ok,
            (unsigned)adc_offset_fail_mask,
            (m3_adjust_voltage != 0U) ? 'U' : 'K');
    OLED_Update();
}

/****************************初始化******************************/
void System_Init(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    KEY_Init();
//  MX_USART1_UART_Init(115200);

    MX_DAC1_Init();
    HAL_DAC_Start(&hdac1, DAC_CHANNEL_2);

    MX_HRTIM1_Init();
    OLED_Init();

    MX_TIM3_Init(50 - 1);
    MX_TIM6_Init(50 - 1);

    MX_DMA_Init();
    MX_ADC1_Init();
    MX_ADC2_Init();
    MX_ADC3_Init();

    HAL_ADC_Start_DMA(&hadc1, ADC1_Data, ADC_BUFFER_SIZE);
    HAL_ADC_Start_DMA(&hadc2, ADC2_Data, ADC_BUFFER_SIZE);
    HAL_ADC_Start_DMA(&hadc3, ADC3_Data, ADC_BUFFER_SIZE);

    HAL_TIM_Base_Start(&htim6);          /* 先让TIM6触发ADC持续转换 */

    (void)Board_CalibrateAdcOffsets();   /* 逐通道自动校准偏置 */

    HAL_TIM_Base_Start_IT(&htim3);       /* 校准完成后再开控制中断 */
}

/***************************中断服务*****************************/
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance != TIM3) return;

    /* 每50us：只做采样和平方累加 */
    uo = ((int32_t)ADC1_Data[0] - (int32_t)adc1_offset) * Uref;
    I2 = ((int32_t)ADC3_Data[0] - (int32_t)adc3_offset) * Iref;
    sum_uu += uo * uo;
    sum_ii += I2 * I2;
#if UI_SENSE_READY
    ui = ((int32_t)ADC2_Data[0] - (int32_t)adc2_offset) * Uref;
    sum_gg += ui * ui;
#endif

    /* 每400点=20ms：出整周期真RMS */
    if (++rms_n >= 400)
    {
        uo_rms = sqrtf(sum_uu * 0.0025f) * Kuo;
        I2_rms = sqrtf(sum_ii * 0.0025f) * Ki2;
#if UI_SENSE_READY
        ui_rms = sqrtf(sum_gg * 0.0025f) * Kui;
#endif
        sum_uu = 0; sum_ii = 0; sum_gg = 0; rms_n = 0;
        ctrl_flag = 1;
    }

    /* 过流锁存：4A封波退Mode0，KEY4清除 */
    if ((fault != 0U) || (I2_rms > 4.0f))
    {
        fault = 1;
        HAL_HRTIM_WaveformOutputStop(&hhrtim1,
            HRTIM_OUTPUT_TA1|HRTIM_OUTPUT_TA2|HRTIM_OUTPUT_TD1|HRTIM_OUTPUT_TD2);
        Mode = 0;
        return;
    }

    /* 每20ms一拍的控制律 */
    if ((ctrl_flag != 0U) && (Mode >= 2))
    {
        ctrl_flag = 0;

        /* 给定软斜坡 0.5V/周期 */
        if      (ref_ramp < uo_target - 0.5f) { ref_ramp += 0.5f; }
        else if (ref_ramp > uo_target + 0.5f) { ref_ramp -= 0.5f; }
        else                                  { ref_ramp  = uo_target; }

        /* 下垂项限斜率 0.3V/周期：K变化或电流突增时参考只能缓慢让位 */
        float32_t droop = (Mode == 3) ? (branch2_virtual_r * I2_rms) : 0.0f;
        if      (droop > droop_slew + 0.3f) { droop_slew += 0.3f; }
        else if (droop < droop_slew - 0.3f) { droop_slew -= 0.3f; }
        else                                { droop_slew  = droop; }

        droop_voltage_ref = ref_ramp - droop_slew;

        float32_t ui_used = 36.0f;
#if UI_SENSE_READY
        if (ui_rms > 20.0f) { ui_used = ui_rms; }
#endif
        /* 前馈扛大头 + 半步长积分收残差 */
        duty_trim += 0.5f * (droop_voltage_ref - uo_rms) / ui_used;
        if      (duty_trim >  0.15f) { duty_trim =  0.15f; }
        else if (duty_trim < -0.15f) { duty_trim = -0.15f; }

        duty = droop_voltage_ref / ui_used + duty_trim;
        if      (duty < 0.02f) { duty = 0.02f; }
        else if (duty > 0.98f) { duty = 0.98f; }
    }

    /* ISR里只刷CMP，Start/Stop只在按键处做 */
    if (Mode >= 1)
    {
        uint16_t cmp = (Mode == 1) ? 17000 : (uint16_t)(duty * 34000.0f);
        HRTIM1->sTimerxRegs[HRTIM_TIMERINDEX_TIMER_A].CMP1xR = cmp;
        HRTIM1->sTimerxRegs[HRTIM_TIMERINDEX_TIMER_D].CMP1xR = cmp;
    }
}

/***************************中断回调*****************************/
void TIM3_IRQHandler(void)
{
  HAL_TIM_IRQHandler(&htim3);
}

/***************************错误处理***************************/
void Error_Handler(void)
{
    while(1)
    {
        HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_0); // 闪烁LED
        HAL_Delay(1000);
    }
}

void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /* 配置调压器为Scale 1模式，以支持最高频率 */
  HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1);

  /* 振荡器配置 */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;                  // 启用外部高速时钟
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;              // 启用PLL
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;      // PLL源为HSE
  RCC_OscInitStruct.PLL.PLLM = RCC_PLLM_DIV2;               // HSE分频: 8MHz / 2 = 4MHz
  RCC_OscInitStruct.PLL.PLLN = 85;                          // PLL倍频: 4MHz * 85 = 340MHz
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;               // PLLP分频: 340MHz / 2 = 170MHz
  RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
  RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /* 时钟树配置 */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;  // 系统时钟源为PLL
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;         // AHB时钟 = 170MHz
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;          // APB1时钟 = 170MHz
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;          // APB2时钟 = 170MHz

  /* 配置FLASH延迟为5个周期，以匹配170MHz主频 */
  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
}