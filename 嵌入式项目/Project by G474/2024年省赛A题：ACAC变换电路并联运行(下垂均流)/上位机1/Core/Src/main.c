#include "main.h"
#include "acac_droop.h"

/***************************函数声明*****************************/
void System_Init(void);
void SystemClock_Config(void);
void LCD_Show(void);

/***************************变量定义*****************************/
uint16_t  EncoderNum=0, KeyNum=0, Mode=0, Key_val=0;    //外部控制参数

float Uref = 3.3f/4095;
float Iref = 3.3f/4095;
float Kuo = 40/16.4f*16.61f/16.11f * 17.25f;
float Kui = 40/16.4f*16.61f;
float Ki1 = 40/5.34f*1.085f;

extern uint16_t adc1_value, adc1_offset;
extern uint16_t adc2_value, adc2_offset;
extern uint16_t adc3_value, adc3_offset;

float32_t Add_theta=value_2pi/400;   //角度增量
float32_t theta=0;                   //角度
float32_t cos_vol,sin_vol;
float32_t duty=0.8f;

/* 上位机1并联自治模式只用本机I1_rms做虚拟阻抗下垂，不能再依赖另一支路电流。 */
float32_t droop_voltage_ref = 0.0f;
float32_t branch1_virtual_r = ACAC_DROOP_DEFAULT_VIRTUAL_R;

uint32_t adc1=0;
uint32_t adc2=0;
uint32_t adc3=0;

#define ADC_BUFFER_SIZE 1

uint32_t ADC1_Data[ADC_BUFFER_SIZE] = {0};
uint32_t ADC2_Data[ADC_BUFFER_SIZE] = {0};
uint32_t ADC3_Data[ADC_BUFFER_SIZE] = {0};
uint32_t ADC4_Data[ADC_BUFFER_SIZE] = {0};

PID_TypeDef ACAC_U;

float32_t uo = 0, uo_rms = 0, ui = 0, uo_target = 30.0f, ui_rms=0;
float32_t I1 = 0, I1_rms = 0, I2 = 0, I2_rms = 0;
uint16_t count = 0;

#define UI_SENSE_READY  0        /* ADC2接好输入电压采样并标定Kui后改1 */
static float32_t sum_uu=0, sum_ii=0, sum_gg=0;
static uint16_t  rms_n=0;
static uint8_t   ctrl_flag=0, fault=0;
static float32_t ref_ramp=0, duty_trim=0, droop_slew=0;

/***************************主函数区*****************************/
int main(void)
{
    System_Init();
	
	MX_CORDIC_Init();        /* 初始化CORDIC - 三角函数硬件加速器 */
	
	GPIO_Test_Init();
	
	UPID_init(&ACAC_U);	
	
	while (1)//主界面 -> 显示参数
    {	
		Key_val = KEY_Scan(1);	
		
		if (Key_val == KEY1_PRES)      { uo_target += (Mode == 3) ? 0.05f : 0.5f; }
		else if (Key_val == KEY5_PRES) { uo_target -= (Mode == 3) ? 0.05f : 0.5f; }

		else if (Key_val == KEY3_PRES && Mode < 3)
		{
			Mode++;
			if (Mode >= 2)                       /* 进闭环：控制状态整体无扰预置 */
			{
				ref_ramp   = uo_rms;
				duty       = uo_rms / 36.0f;     /* 关键补充：duty预置到当前工作点 */
				duty_trim  = 0.0f;
				droop_slew = 0.0f;
			}
			HAL_HRTIM_WaveformOutputStart(&hhrtim1, HRTIM_OUTPUT_TA1|HRTIM_OUTPUT_TA2|HRTIM_OUTPUT_TD1|HRTIM_OUTPUT_TD2);
		}
		else if (Key_val == KEY4_PRES)
		{
			if (Mode > 0) { Mode--; }
			fault = 0;                    /* 无条件清除：跳闸后Mode已被ISR清0 */
			HAL_HRTIM_WaveformOutputStop(&hhrtim1, HRTIM_OUTPUT_TA1|HRTIM_OUTPUT_TA2|HRTIM_OUTPUT_TD1|HRTIM_OUTPUT_TD2);
		}

		LCD_Show();
	}
}

void LCD_Show(void)
{	
	LCD_printf(10, line1, BLACK, WHITE, 12, 0, "uo_rms: %.3f   ", uo_rms);	
	LCD_printf(10, line2, BLACK, WHITE, 12, 0, "uo_tar: %.3f   ", uo_target);
	LCD_printf(10, line3, BLACK, WHITE, 12, 0, "u_cmd: %.3f   ", droop_voltage_ref);
	LCD_printf(10, line4, BLACK, WHITE, 12, 0, "I1/Rv: %.2f %.2f ", I1_rms, branch1_virtual_r);
	LCD_printf(10, line5, BLACK, WHITE, 12, 0, "ACAC: %d", Mode);
	LCD_printf(10, line6, BLACK, WHITE, 12, 0, "Off: %.3f %.3f %u ",
			   adc1_offset * Uref, adc3_offset * Iref, adc_offset_calibration_ok);
}
/****************************初始化******************************/
void System_Init(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();	
	LCD_Init();
	LCD_Fill(0,0,LCD_W,LCD_H,WHITE);
	KEY_Init();
//	MX_uoART1_UART_Init(115200);
	
	MX_DAC1_Init();
	HAL_DAC_Start(&hdac1, DAC_CHANNEL_2);
	
	MX_HRTIM1_Init();

//	MX_TIM1_Init(8500 - 1);
	
	MX_TIM3_Init(50 - 1);  
	MX_TIM6_Init(50 - 1);	
	
	MX_DMA_Init();
	MX_ADC1_Init();
	MX_ADC2_Init();
	MX_ADC3_Init();
//	MX_ADC4_Init();
	
	HAL_ADC_Start_DMA(&hadc1, ADC1_Data, ADC_BUFFER_SIZE);
	HAL_ADC_Start_DMA(&hadc2, ADC2_Data, ADC_BUFFER_SIZE);
	HAL_ADC_Start_DMA(&hadc3, ADC3_Data, ADC_BUFFER_SIZE);
//	HAL_ADC_Start_DMA(&hadc4, ADC4_Data, ADC_BUFFER_SIZE);
	
	HAL_TIM_Base_Start(&htim6);
	
	(void)Board_CalibrateAdcOffsets();

	HAL_TIM_Base_Start_IT(&htim3); 	
}

/***************************中断服务*****************************/
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance != TIM3) return;

    /* 每50μs：只做采样和平方累加 */
	uo = ((int32_t)ADC1_Data[0] - (int32_t)adc1_offset) * Uref;
	ui = ((int32_t)ADC2_Data[0] - (int32_t)adc2_offset) * Uref;
    I1 = ((int32_t)ADC3_Data[0] - (int32_t)adc3_offset) * Iref;
	
    sum_uu += uo*uo;  sum_ii += I1*I1;  sum_gg += ui*ui;

    /* 每400点=20ms：出整周期真RMS */
    if (++rms_n >= 400)
    {
        uo_rms = sqrtf(sum_uu*0.0025f) * Kuo;
        I1_rms = sqrtf(sum_ii*0.0025f) * Ki1;
        ui_rms = sqrtf(sum_gg*0.0025f) * Kui;
        sum_uu=0; sum_ii=0; sum_gg=0; rms_n=0;
        ctrl_flag = 1;
    }

    /* 过流锁存：3A封波退Mode0，按KEY4清除 */
    if (fault || I1_rms > 4.0f)
    {
        fault = 1;
        HAL_HRTIM_WaveformOutputStop(&hhrtim1, HRTIM_OUTPUT_TA1|HRTIM_OUTPUT_TA2|HRTIM_OUTPUT_TD1|HRTIM_OUTPUT_TD2);
        Mode = 0;
        return;
    }

    /* 每20ms一拍的控制律 */
    if (ctrl_flag && Mode >= 2)
    {
        ctrl_flag = 0;

        if      (ref_ramp < uo_target-0.5f) ref_ramp += 0.5f;   /* 给定软斜坡 */
        else if (ref_ramp > uo_target+0.5f) ref_ramp -= 0.5f;
        else                                ref_ramp  = uo_target;

        float32_t droop = (Mode==3) ? branch1_virtual_r * I1_rms : 0.0f;
        if      (droop > droop_slew+0.3f) droop_slew += 0.3f;   /* 下垂限斜率 */
        else if (droop < droop_slew-0.3f) droop_slew -= 0.3f;
        else                              droop_slew  = droop;
        droop_voltage_ref = ref_ramp - droop_slew;

        float32_t ui_uoed = 36.0f;
		
#if UI_SENSE_READY
        if (ui_rms > 20.0f) ui_uoed = ui_rms;
#endif
        /* 前馈扛95% + 半步长积分收残差（0.5=半拍步长，1.0即一拍收敛的deadbeat） */
        duty_trim += 0.5f * (droop_voltage_ref - uo_rms) / ui_uoed;
        if      (duty_trim >  0.15f) duty_trim =  0.15f;
        else if (duty_trim < -0.15f) duty_trim = -0.15f;

        duty = droop_voltage_ref / ui_uoed + duty_trim;
        if      (duty < 0.02f) duty = 0.02f;
        else if (duty > 0.98f) duty = 0.98f;
    }

    if (Mode >= 1)   /* ISR里只刷CMP，不再调Start */
    {
        uint16_t cmp = (Mode==1) ? 17000 : (uint16_t)(duty * 34000.0f);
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
//  SCB->CPACR |= ((3 << 10*2) | (3 << 11*2));  // CPACR register
	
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
  RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;               // 其他PLL输出分频（根据需要调整）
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
