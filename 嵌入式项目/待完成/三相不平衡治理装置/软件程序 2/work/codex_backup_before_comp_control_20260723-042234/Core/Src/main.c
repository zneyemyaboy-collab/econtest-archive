#include "main.h"

/***************************函数声明*****************************/
void System_Init(void);
void SystemClock_Config(void);
void LCD_Show(void);
static void Telemetry_SendFireWater(void);

/***************************宏定义*******************************/
#define CONTROL_ISR_FREQ_HZ 20000.0f  /* HRTIM 触发 ADC1 DMA 完成中断频率 */

/* 母线霍尔电压传感器的中点偏置(counts)：实测标定值。
   该偏置不能开机自动校准——自取电架构下 MCU 上电时母线已被体二极管
   预充带电，且直流平均不掉，自动校会把真实母线电压误当偏置扣除。
   重新标定方法：传感器原边断开(输入确认为0V)时读 ADC 原始值，填到这里。 */
#define UDC_OFFSET_COUNTS   1996.0f

/* 与 PLECS Comp_Ctrl C-Script 一致的单频 QPR 参数。
   当前只完成初始化；源电流比例和方向完成实测前禁止执行闭环和开波。 */
#define COMP_QPR_KP        4.25f
#define COMP_QPR_KR        325.0f
#define COMP_QPR_WC        5.0f
#define COMP_QPR_W0        314.159265f
#define COMP_QPR_TS        (1.0f / CONTROL_ISR_FREQ_HZ)
#define COMP_VPK_NOMINAL   33.941125f  /* 仿真 Vpk：24Vrms * sqrt(2) */
#define COMP_SQRT2         1.41421356f

/* 这只是负载电流采样量程异常诊断，不等价于补偿桥臂过流保护。
   真正开波前仍须完成源电流比例/方向校准及硬件 COMP->HRTIM FAULT。 */
#define ILOAD_PEAK_LIMIT       6.0f
#define ILOAD_RANGE_DEBOUNCE   2U

/* 十路 FireWater 文本帧按 Ua,Ub,Uc,iLa,iLb,iLc,IsaV,IsbV,IscV,Udc 排列。
   IsaV/IsbV/IscV 是去偏置后的传感器输出电压，取得 A/V 标定系数后再换算安培。
   100 Hz 时保留足够的 115200 波特率余量。 */
#define TELEMETRY_PERIOD_MS 10U

/***************************变量定义*****************************/
/* ---- ADC DMA 缓冲与换算系数 ---- */
uint32_t ADC1_Data[ADC1_BUFFER_SIZE] = {0};
uint32_t ADC2_Data[ADC2_BUFFER_SIZE] = {0};
uint32_t ADC3_Data[ADC3_BUFFER_SIZE] = {0};
uint32_t ADC4_Data[ADC4_BUFFER_SIZE] = {0};
uint32_t ADC5_Data[ADC5_BUFFER_SIZE] = {0};

float32_t Uref = 0.00080586f, Iref = 0.00080586f;   /* 0.00080586 = 3.3f/4095 */

/* ---- 测量结果：瞬时值（供参考值计算和诊断使用，每 50us 刷新） ---- */
float32_t Uan = 0, Ubn = 0, Ucn = 0;   /* 三相相电压(对N) [V] */
float32_t ILa = 0, ILb = 0, ILc = 0;   /* 三相负载电流 [A] */
float32_t Isa_sense_v = 0, Isb_sense_v = 0, Isc_sense_v = 0; /* 源电流传感器去偏置电压 [V] */
float32_t Udc = 0;                     /* 母线电压瞬时值 [V] */
float32_t I0 = 0.0f;                   /* 负载零序电流 = (iLa+iLb+iLc)/3 */
float32_t I0_rms = 0.0f;

/* 仿真控制律的参考值前半段：is_ref = G*u，ic_ref = iL-is_ref。
   PA0/PB1/PB2 的 A/V 比例和正方向验收前，只计算参考值，不能闭合 QPR 电流环。 */
float32_t Isa_ref = 0, Isb_ref = 0, Isc_ref = 0;
float32_t Ica_ref = 0, Icb_ref = 0, Icc_ref = 0;
static float32_t source_conductance_ref = 0.0f;

/* ---- 测量结果：仪表式块RMS显示值（每 400 拍=20ms=一个工频周期结算一次，
   稳态下每块覆盖整周期、块块结果相同，屏显读数稳定，便于校准；
   结构与 2024省赛A题 工程一致） ---- */
float32_t Uan_rms = 0, Ubn_rms = 0, Ucn_rms = 0;
float32_t ILa_rms = 0, ILb_rms = 0, ILc_rms = 0;
float32_t Isa_sense_v_rms = 0, Isb_sense_v_rms = 0, Isc_sense_v_rms = 0;
float32_t Udc_meas = 0;                /* 母线电压 20ms 块平均值 [V] */

static float32_t sum_ua = 0, sum_ub = 0, sum_uc = 0;    /* 块RMS平方累加器 */
static float32_t sum_ila = 0, sum_ilb = 0, sum_ilc = 0;
static float32_t sum_isa_v = 0, sum_isb_v = 0, sum_isc_v = 0;
static float32_t sum_udc = 0;                            /* 母线块平均累加器 */
static uint16_t  rms_n = 0;                              /* 块内采样计数 */

/* 三相 QPR 状态先按仿真参数初始化；反馈通道补齐前不更新状态、不输出调制波。 */
static QPRController comp_qpr_a;
static QPRController comp_qpr_b;
static QPRController comp_qpr_c;

/* ADC1 DMA 完成表示本 PWM 周期的十路同步样本均已就绪。 */
static volatile uint8_t g_control_update_enabled = 0U;
volatile uint32_t g_adc_control_isr_count = 0U;

/* ---- 按键与安全状态 ---- */
uint16_t Key_val = 0;
volatile uint8_t g_compensation_request = 0U;  /* KEY3 请求启动，KEY4 取消 */
volatile uint8_t g_adc_calibration_fault = 1U;
volatile uint8_t g_source_current_scale_ready = 0U;   /* A/V 比例和正方向实测通过后置1 */
volatile uint8_t g_compensation_feedback_ready = 0U; /* 由源/负载电流计算 ic 前保持0 */
volatile uint8_t g_measurement_fault = 0U;
volatile uint32_t g_adc_error_code = 0U;
volatile float32_t g_trip_peak = 0;    /* 负载电流量程异常时的最大绝对值 [A] */

/***************************主函数区*****************************/
/* 在寄存器层面关闭全部 12 路 HRTIM 输出（TA1..TF2）。
   不依赖 HAL 句柄，可在任意上下文中安全调用，包括故障处理函数。
   ODISR 的第 i 位对应第 i 路输出，写 1 表示关闭该输出。 */
static inline void PowerStage_DisableAll(void)
{
    HRTIM1->sCommonRegs.ODISR = 0x00000FFFU;
}

/* 仅从主循环发送，不能放进 20 kHz ADC 控制中断。
   VOFA 选择 FireWater 协议；每帧必须以换行结束，才能被识别为一组波形数据。 */
static void Telemetry_SendFireWater(void)
{
    static uint32_t last_tx_ms = 0U;
    uint32_t now_ms = HAL_GetTick();
    char frame[160];
    int frame_len;

    if ((uint32_t)(now_ms - last_tx_ms) < TELEMETRY_PERIOD_MS)
    {
        return;
    }
    last_tx_ms = now_ms;

    frame_len = snprintf(frame, sizeof(frame),
                         "%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.4f,%.4f,%.4f,%.2f\r\n",
                         (double)Uan, (double)Ubn, (double)Ucn,
                         (double)ILa, (double)ILb, (double)ILc,
                         (double)Isa_sense_v, (double)Isb_sense_v,
                         (double)Isc_sense_v,
                         (double)Udc);
    if ((frame_len > 0) && ((uint32_t)frame_len < sizeof(frame)))
    {
        (void)HAL_UART_Transmit(&huart1, (uint8_t *)frame,
                                (uint16_t)frame_len, 5U);
    }
}

int main(void)
{
    System_Init();

	while (1)
    {
		Key_val = KEY_Scan(1);
		if (Key_val == KEY3_PRES)
		{
			/* 记录启动请求，但源电流比例/方向验收前绝不使能 HRTIM 输出。 */
			g_compensation_request = 1U;
		}
		else if (Key_val == KEY4_PRES)
		{
			g_compensation_request = 0U;
		}

		/* 当前版本只完成十路采样，所有按键路径仍保持硬封波。 */
		PowerStage_DisableAll();
		Telemetry_SendFireWater();
		LCD_Show();
	}
}

void LCD_Show(void)
{
	LCD_printf(1, line1, BLACK, WHITE, 12, 0, "ADC10 PWM LOCKED  ");
	LCD_printf(1, line2, BLACK, WHITE, 12, 0, "REQ:%u CAL:%u SCL:%u ",
			   (unsigned int)g_compensation_request,
			   (unsigned int)(g_adc_calibration_fault == 0U),
			   (unsigned int)g_source_current_scale_ready);
	LCD_printf(1, line3, BLACK, WHITE, 12, 0, "Ua:%3.2f ", Uan_rms);
	LCD_printf(1, line4, BLACK, WHITE, 12, 0, "Ub:%3.2f ", Ubn_rms);
	LCD_printf(1, line5, BLACK, WHITE, 12, 0, "Uc:%3.2f ", Ucn_rms);
	LCD_printf(82, line3, BLACK, WHITE, 12, 0, "ISa:%3.3f ", Isa_sense_v_rms);
	LCD_printf(82, line4, BLACK, WHITE, 12, 0, "ISb:%3.3f ", Isb_sense_v_rms);
	LCD_printf(82, line5, BLACK, WHITE, 12, 0, "ISc:%3.3f ", Isc_sense_v_rms);
	LCD_printf(1, line6, BLACK, WHITE, 12, 0, "ILa:%3.2f ILb:%3.2f ", ILa_rms, ILb_rms);
	LCD_printf(1, line7, BLACK, WHITE, 12, 0, "ILc:%3.2f Ud:%3.2f ", ILc_rms, Udc_meas);
	LCD_printf(1, line8, BLACK, WHITE, 12, 0, "M:%03lX F:%u NEED A/V ",
			   (unsigned long)adc_offset_fail_mask,
			   (unsigned int)g_measurement_fault);
}
/****************************初始化******************************/
void System_Init(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();	
	MX_CORDIC_Init();        /* 初始化CORDIC - 三角函数硬件加速器 */
	LCD_Init();
	LCD_Fill(0,0,LCD_W,LCD_H,WHITE);
	KEY_Init();
	MX_USART1_UART_Init(115200);  /* PC4 单向遥测 TX，PA10 保留给 HRTIM B 相 PWM。 */
	
	MX_HRTIM1_Init();
	/* 补偿电流采样与硬件比较器链路尚未核实，先在寄存器层面封锁全部输出。 */
	PowerStage_DisableAll();
	
	MX_DMA_Init();
	MX_ADC1_Init();
	MX_ADC2_Init();
	MX_ADC3_Init();
	MX_ADC4_Init();
	MX_ADC5_Init();
	
	if (ADC_TestMapping() == 0U)      //映射自检
	{
		Error_Handler();
	}

	if ((HAL_ADC_Start_DMA(&hadc1, ADC1_Data, ADC1_BUFFER_SIZE) != HAL_OK) ||
		(HAL_ADC_Start_DMA(&hadc2, ADC2_Data, ADC2_BUFFER_SIZE) != HAL_OK) ||
		(HAL_ADC_Start_DMA(&hadc3, ADC3_Data, ADC3_BUFFER_SIZE) != HAL_OK) ||
		(HAL_ADC_Start_DMA(&hadc4, ADC4_Data, ADC4_BUFFER_SIZE) != HAL_OK) ||
		(HAL_ADC_Start_DMA(&hadc5, ADC5_Data, ADC5_BUFFER_SIZE) != HAL_OK))
	{
		Error_Handler();
	}
	ADC_ControlSync_Enable();

	HRTIM_Counters_StartSync();

	/* HRTIM 触发已运行、DMA 缓冲开始刷新，此时逐路标定各信号的静态中点偏置
	   （每路约 0.31s，九路全校约 2.8s；母线直流通道不自动校零）。
	   任一路失败都会置故障并继续显示数据，但不允许开波。 */
	g_adc_calibration_fault =
		(Board_CalibrateAdcOffsets() == HAL_OK) ? 0U : 1U;

	/* 参数与当前 PLECS Comp_Ctrl 保持一致；源电流比例/方向未验收时不调用 QPR_Update。 */
	QPR_Init(&comp_qpr_a, COMP_QPR_KP, COMP_QPR_KR,
			 COMP_QPR_W0, COMP_QPR_WC, COMP_QPR_TS);
	QPR_Init(&comp_qpr_b, COMP_QPR_KP, COMP_QPR_KR,
			 COMP_QPR_W0, COMP_QPR_WC, COMP_QPR_TS);
	QPR_Init(&comp_qpr_c, COMP_QPR_KP, COMP_QPR_KR,
			 COMP_QPR_W0, COMP_QPR_WC, COMP_QPR_TS);

	g_control_update_enabled = 1U;
	PowerStage_DisableAll();
}

/***************************中断服务*****************************/
static void Control_UpdateISR(void)
{
	static uint16_t range_fault_count = 0U;

	g_adc_control_isr_count++;

	/* HRTIM TRG1 同步触发十路 ADC，每 50us 刷新一次。
	   必须先转成浮点数再减偏置，避免无符号减法在负半周下溢。 */
	Uan = ((float32_t)ADC1_Data[ADC1_UA_INDEX] - adc_offset_Ua)* Uref * 40.0f / 7.8f * 8.05f / 23.81f * 24.158f;      /* PA2  */
	Ubn = ((float32_t)ADC2_Data[ADC2_UB_INDEX] - adc_offset_Ub)* Uref * 40.0f / 13.84f * 14.335f / 24.15f* 24.213f / 23.86f * 23.95f;      /* PA4  */
	Ucn = ((float32_t)ADC3_Data[ADC3_UC_INDEX] - adc_offset_Uc)* Uref * 40.0f / 12.92f * 13.47f / 24.05f * 24.212f;    /* PE9  */
	Udc = ((float32_t)ADC3_Data[ADC3_VBUS_INDEX] - UDC_OFFSET_COUNTS)* Uref * 40.0f / 9.3f * 71.6f / 92.0f * 71.6f;                                           /* PE13 */

	ILa = ((float32_t)ADC4_Data[ADC4_ILA_INDEX] - adc_offset_ILa)* Iref / 0.2f * 1.0f / 0.61f * 0.652f / 2.56f * 2.49f / 8.58f * 1.06f /0.08f * 1.03f; /* PE14 */
	ILb = ((float32_t)ADC5_Data[ADC5_ILB_INDEX] - adc_offset_ILb)* Iref / 0.5f * 3.0f / 1.21f * 1.16f / 2.4f * 2.41f / 0.87f * 0.85f / 0.75f * 1.15f;  /* PE8  */
	ILc = ((float32_t)ADC1_Data[ADC1_ILC_INDEX] - adc_offset_ILc)* Iref / 0.5f * 1.37f / 0.85f * 1.055f / 2.29f * 2.31f / 5.53f * 1.07f / 0.114f * 1.05f; /* PA3 */

	/* 新增三路源电流通道目前只换算到传感器去偏置输出电压。
	   每相完成已知正/负电流标定后，再乘各自 A/V 系数并确认正方向。 */
	Isa_sense_v = ((float32_t)ADC1_Data[ADC1_ISA_INDEX] - adc_offset_ISa) * Iref / 0.2f * 1.0f / 0.61f * 0.652f / 2.56f * 2.49f; /* PA0 */
	Isb_sense_v = ((float32_t)ADC3_Data[ADC3_ISB_INDEX] - adc_offset_ISb) * Iref / 0.5f * 3.0f / 1.21f * 1.16f / 2.4f * 2.41f; /* PB1 */
	Isc_sense_v = ((float32_t)ADC2_Data[ADC2_ISC_INDEX] - adc_offset_ISc) * Iref / 0.5f * 1.37f / 0.85f * 1.055f / 2.29f * 2.31f; /* PB2 */

	/* 与仿真保持同一参考值定义。RMS 更新前使用上一工频周期的电导。 */
	Isa_ref = source_conductance_ref * Uan;
	Isb_ref = source_conductance_ref * Ubn;
	Isc_ref = source_conductance_ref * Ucn;
	Ica_ref = ILa - Isa_ref;
	Icb_ref = ILb - Isb_ref;
	Icc_ref = ILc - Isc_ref;

	/* 每 400 拍恰好覆盖 50Hz 的一个周期，计算块 RMS 和母线块平均。 */
	sum_ua  += Uan * Uan;
	sum_ub  += Ubn * Ubn;
	sum_uc  += Ucn * Ucn;
	sum_ila += ILa * ILa;
	sum_ilb += ILb * ILb;
	sum_ilc += ILc * ILc;
	sum_isa_v += Isa_sense_v * Isa_sense_v;
	sum_isb_v += Isb_sense_v * Isb_sense_v;
	sum_isc_v += Isc_sense_v * Isc_sense_v;
	sum_udc += Udc;

	if (++rms_n >= 400U)
	{
		float32_t current_rms_mean;

		Uan_rms = sqrtf(sum_ua  * 0.0025f);
		Ubn_rms = sqrtf(sum_ub  * 0.0025f);
		Ucn_rms = sqrtf(sum_uc  * 0.0025f);
		ILa_rms = sqrtf(sum_ila * 0.0025f);
		ILb_rms = sqrtf(sum_ilb * 0.0025f);
		ILc_rms = sqrtf(sum_ilc * 0.0025f);
		Isa_sense_v_rms = sqrtf(sum_isa_v * 0.0025f);
		Isb_sense_v_rms = sqrtf(sum_isb_v * 0.0025f);
		Isc_sense_v_rms = sqrtf(sum_isc_v * 0.0025f);
		Udc_meas = sum_udc * 0.0025f;

		/* 严格复现仿真：Iref_amp=sqrt(2)*三相负载RMS均值，G=Iref_amp/Vpk。
		   电压采样未建立时强制 G=0，避免无源状态产生无意义参考值。 */
		current_rms_mean = (ILa_rms + ILb_rms + ILc_rms) * 0.333333f;
		if ((Uan_rms + Ubn_rms + Ucn_rms) > 3.0f)
		{
			source_conductance_ref =
				(COMP_SQRT2 * current_rms_mean) / COMP_VPK_NOMINAL;
		}
		else
		{
			source_conductance_ref = 0.0f;
		}

		sum_ua = 0.0f;
		sum_ub = 0.0f;
		sum_uc = 0.0f;
		sum_ila = 0.0f;
		sum_ilb = 0.0f;
		sum_ilc = 0.0f;
		sum_isa_v = 0.0f;
		sum_isb_v = 0.0f;
		sum_isc_v = 0.0f;
		sum_udc = 0.0f;
		rms_n = 0U;
	}

	I0 = (ILa + ILb + ILc) * 0.333333f;
	I0_rms = cac_rms_I0(I0);

	/* 仅诊断负载电流采样是否超出预期范围；不可替代桥臂电流保护。 */
	if ((fabsf(ILa) > ILOAD_PEAK_LIMIT) ||
		(fabsf(ILb) > ILOAD_PEAK_LIMIT) ||
		(fabsf(ILc) > ILOAD_PEAK_LIMIT))
	{
		if (range_fault_count < ILOAD_RANGE_DEBOUNCE)
		{
			range_fault_count++;
		}
		if (range_fault_count >= ILOAD_RANGE_DEBOUNCE)
		{
			g_trip_peak = fabsf(ILa);
			if (fabsf(ILb) > g_trip_peak) g_trip_peak = fabsf(ILb);
			if (fabsf(ILc) > g_trip_peak) g_trip_peak = fabsf(ILc);
			g_measurement_fault = 1U;
		}
	}
	else
	{
		range_fault_count = 0U;
	}

	/* 三路源电流已接入，但其 A/V 比例和正方向尚未验收，因此本版本始终封波。
	   采样、RMS、LCD 和遥测仍持续运行，便于先完成低压信号校验。 */
	if ((g_compensation_request == 0U) ||
		(g_adc_calibration_fault != 0U) ||
		(g_compensation_feedback_ready == 0U) ||
		(g_measurement_fault != 0U))
	{
		PowerStage_DisableAll();
	}
}

/* ADC1 是当前映射中转换时间最长的序列；其 DMA 完成时，
   其余四个 ADC 的本周期样本也已经写入各自缓冲区。 */
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
	if ((hadc->Instance == ADC1) && (g_control_update_enabled != 0U))
	{
		Control_UpdateISR();
	}
}

/* ADC 溢出和 ADC-DMA 搬运错误最终都会进入本回调。
   错误一旦出现即锁存并封波，禁止未来闭环继续使用旧样本。 */
void HAL_ADC_ErrorCallback(ADC_HandleTypeDef *hadc)
{
	if (hadc != NULL)
	{
		g_adc_error_code |= HAL_ADC_GetError(hadc);
	}
	g_measurement_fault = 1U;
	PowerStage_DisableAll();
}

/***************************错误处理***************************/
void Error_Handler(void)
{
	HRTIM1->sCommonRegs.ODISR = 0x00000FFFU; /* 故障处理：先关闭全部 12 路 HRTIM PWM 输出 */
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
  /* 170MHz 必须使用 Range1 Boost 模式；普通 Range1 规格最高仅到 150MHz */
  HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1_BOOST);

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
  /* Range1 Boost @170MHz -> 4 个等待周期（见 RM0440）；原为 5（多一个空等周期） */
  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
  {
    Error_Handler();
  }
}
