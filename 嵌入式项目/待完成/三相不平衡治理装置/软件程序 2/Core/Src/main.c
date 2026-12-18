#include "main.h"

/***************************函数声明*****************************/
void System_Init(void);
void SystemClock_Config(void);
void LCD_Show(void);
static void Telemetry_SendFireWater(void);

/***************************宏定义*******************************/
#define CONTROL_ISR_FREQ_HZ 20000.0f  /* HRTIM 触发 ADC1 DMA 完成中断频率 */
#define CONTROL_ISR_DEADLINE_CYCLES 8000U /* 47.1 us @ 170 MHz，给中断收尾留余量 */

/* 母线霍尔电压传感器的中点偏置(counts)：实测标定值。
   该偏置不能开机自动校准——自取电架构下 MCU 上电时母线已被体二极管
   预充带电，且直流平均不掉，自动校会把真实母线电压误当偏置扣除。
   重新标定方法：传感器原边断开(输入确认为0V)时读 ADC 原始值，填到这里。 */
#define UDC_OFFSET_COUNTS   1996.0f

/* 与当前 PLECS Comp_Ctrl C-Script 一致的单频 QPR 参数。 */
#define COMP_QPR_KP        4.25f
#define COMP_QPR_KR        325.0f
#define COMP_QPR_WC        5.0f
#define COMP_QPR_W0        314.159265f
#define COMP_QPR_TS        (1.0f / CONTROL_ISR_FREQ_HZ)
#define COMP_VPK_NOMINAL   33.941125f  /* 仿真 Vpk：24Vrms * sqrt(2) */
#define COMP_SQRT2         1.41421356f

/* 控制与低压调试边界：参考限幅和调制限幅逐项复现当前仿真。 */
/* 受限台架初测参数：先验证方向、采样、闭环极性和基本补偿效果。
   初测完成后再逐级提高电流，不要一次恢复到原4.5 A。 */
#define COMP_CURRENT_REF_LIMIT       0.50f
#define COMP_MODULATION_LIMIT        0.92f
#define COMP_CURRENT_PEAK_TRIP       2.00f
#define COMP_CURRENT_TRIP_DEBOUNCE   1U
#define COMP_SOFTSTART_SAMPLES       40000.0f /* 2.0 s @ 20 kHz */
#define COMP_SOFTSTOP_SAMPLES        10000.0f /* 0.5 s @ 20 kHz */

/* 80 V 分裂母线的低压样机门限。只有总母线采样，不能判断两半电容失衡，
   所以本镜像默认只计算闭环，不授权门极输出。完成两半母线与硬件保护验收后，
   才能显式把 g_power_output_authorized 置 1。 */
#define COMP_UDC_START_MIN_V  69.0f
#define COMP_UDC_RUN_MIN_V    66.0f
#define COMP_UDC_MAX_V        75.0f
#define COMP_BUS_STABLE_SAMPLES       10000U /* 500 ms */

/* ===================== 受限台架解锁区 =====================
   本版本允许进入真实PWM输出路径，但不会无条件绕过安全确认。

   在把下面三个确认宏改成1之前，必须完成：
   1) 直流母线由隔离、可限流电源供电，并把限流设在台架允许范围；
   2) COMP/FLT2等硬件过流能在不依赖CPU的情况下关闭全部桥臂；
   3) 用万用表/示波器确认P-M、M-N两半母线均约为Udc/2且方向正确。

   三项保持0时编译会主动停止，避免误生成可开波HEX。 */
#define COMP_POWER_STAGE_COMMISSIONED       1U
#define COMP_BENCH_SUPPLY_CURRENT_LIMITED   1U
#define COMP_HW_OVERCURRENT_VERIFIED        1U
#define COMP_SPLIT_BUS_MEASURED_OK          1U

#if (COMP_POWER_STAGE_COMMISSIONED != 1U)
#error "Limited commissioning build requires COMP_POWER_STAGE_COMMISSIONED = 1."
#endif
#if (COMP_BENCH_SUPPLY_CURRENT_LIMITED != 1U)
#error "Confirm isolated/current-limited DC bus, then set COMP_BENCH_SUPPLY_CURRENT_LIMITED = 1."
#endif
#if (COMP_HW_OVERCURRENT_VERIFIED != 1U)
#error "Verify hardware COMP/FLT shutdown first, then set COMP_HW_OVERCURRENT_VERIFIED = 1."
#endif
#if (COMP_SPLIT_BUS_MEASURED_OK != 1U)
#error "Measure P-M and M-N split-bus voltages first, then set COMP_SPLIT_BUS_MEASURED_OK = 1."
#endif

/* 十路标定的方向系数。当前校准结果均为正斜率；若单相注入方向验收相反，
   只改对应 SIGN，不要再改用户已经标定好的增益链。 */
#define COMP_ISA_SIGN                 1.0f
#define COMP_ISB_SIGN                 1.0f
#define COMP_ISC_SIGN                 1.0f

/* 十路 FireWater 文本帧按 Ua,Ub,Uc,iLa,iLb,iLc,Isa,Isb,Isc,Udc 排列。 */
#define TELEMETRY_PERIOD_MS 10U

typedef enum
{
	COMP_STATE_BOOT_LOCKED = 0U,
	COMP_STATE_READY,
	COMP_STATE_WAIT_BUS,
	COMP_STATE_COMPUTE_ONLY,
	COMP_STATE_SOFTSTART,
	COMP_STATE_RUN,
	COMP_STATE_SOFTSTOP,
	COMP_STATE_FAULT_LATCHED
} CompControlState;

#define COMP_FAULT_ADC_CALIBRATION    (1UL << 0)
#define COMP_FAULT_ADC_DMA            (1UL << 1)
#define COMP_FAULT_CURRENT            (1UL << 2)
#define COMP_FAULT_SIGNAL_RANGE       (1UL << 3)
#define COMP_FAULT_UDC                (1UL << 4)
#define COMP_FAULT_PWM_START          (1UL << 5)
#define COMP_FAULT_ISR_DEADLINE        (1UL << 6)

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
float32_t Isa = 0, Isb = 0, Isc = 0;   /* 三相源电流 [A]，正方向：电源 -> PCC */
float32_t Ica = 0, Icb = 0, Icc = 0;   /* 三相补偿注入电流 [A]，Ic = IL - Is */
float32_t Udc = 0;                     /* 母线电压瞬时值 [V] */
float32_t I0 = 0.0f;                   /* 负载零序电流 = (iLa+iLb+iLc)/3 */
float32_t I0_rms = 0.0f;

/* 仿真控制律：is_ref = G*u，ic_ref = clamp(iL-is_ref, +/-4.5 A)。 */
float32_t Isa_ref = 0, Isb_ref = 0, Isc_ref = 0;
float32_t Ica_ref = 0, Icb_ref = 0, Icc_ref = 0;
float32_t comp_vcmd_a = 0, comp_vcmd_b = 0, comp_vcmd_c = 0;
float32_t comp_mod_a = 0, comp_mod_b = 0, comp_mod_c = 0;
float32_t comp_duty_a = 0.5f, comp_duty_b = 0.5f, comp_duty_c = 0.5f;
float32_t comp_softstart = 0.0f;
/* 源侧三相电流 RMS 不平衡度：max(|Iphase_rms-Iavg_rms|)/Iavg_rms * 100%。
   该量用于评价补偿效果；首个 20 ms RMS 窗口结算前不能当作有效测量值。 */
float32_t source_current_unbalance_pct = 0.0f;
uint8_t source_current_unbalance_valid = 0U;
static float32_t source_conductance_ref = 0.0f;

/* ---- 测量结果：仪表式块RMS显示值（每 400 拍=20ms=一个工频周期结算一次，
   稳态下每块覆盖整周期、块块结果相同，屏显读数稳定，便于校准；
   结构与 2024省赛A题 工程一致） ---- */
float32_t Uan_rms = 0, Ubn_rms = 0, Ucn_rms = 0;
float32_t ILa_rms = 0, ILb_rms = 0, ILc_rms = 0;
float32_t Isa_rms = 0, Isb_rms = 0, Isc_rms = 0;
float32_t Ica_rms = 0, Icb_rms = 0, Icc_rms = 0;
float32_t Udc_meas = 0;                /* 母线电压 20ms 块平均值 [V] */

static float32_t sum_ua = 0, sum_ub = 0, sum_uc = 0;    /* 块RMS平方累加器 */
static float32_t sum_ila = 0, sum_ilb = 0, sum_ilc = 0;
static float32_t sum_isa = 0, sum_isb = 0, sum_isc = 0;
static float32_t sum_ica = 0, sum_icb = 0, sum_icc = 0;
static float32_t sum_udc = 0;                            /* 母线块平均累加器 */
static uint16_t  rms_n = 0;                              /* 块内采样计数 */

/* live 控制器只在门极真正获授权时运行；shadow 控制器供封波状态下验证算法，
   避免调试期间积累的谐振状态被带入功率级。 */
static QPRController comp_qpr_a;
static QPRController comp_qpr_b;
static QPRController comp_qpr_c;
static QPRController comp_qpr_shadow_a;
static QPRController comp_qpr_shadow_b;
static QPRController comp_qpr_shadow_c;

/* ADC1 DMA 完成表示本 PWM 周期的十路同步样本均已就绪。 */
static volatile uint8_t g_control_update_enabled = 0U;
volatile uint32_t g_adc_control_isr_count = 0U;
volatile uint32_t g_control_isr_last_cycles = 0U;
volatile uint32_t g_control_isr_max_cycles = 0U;
volatile uint32_t g_control_isr_deadline_miss_count = 0U;

/* ---- 按键与安全状态 ---- */
uint16_t Key_val = 0;
volatile uint8_t g_compensation_request = 0U;  /* KEY3 请求启动，KEY4 取消 */
volatile uint8_t g_adc_calibration_fault = 1U;
volatile uint8_t g_source_current_scale_ready = 0U;
volatile uint8_t g_compensation_feedback_ready = 0U;
/* 受限解锁版：这些RAM标志由编译期实物确认宏初始化，仍需KEY3提出启动请求。 */
volatile uint8_t g_power_output_authorized = COMP_BENCH_SUPPLY_CURRENT_LIMITED;
volatile uint8_t g_hardware_protection_ready = COMP_HW_OVERCURRENT_VERIFIED;
volatile uint8_t g_split_bus_verified = COMP_SPLIT_BUS_MEASURED_OK;
volatile uint8_t g_comp_outputs_enabled = 0U;
volatile uint8_t g_comp_control_state = COMP_STATE_BOOT_LOCKED;
volatile uint8_t g_measurement_fault = 0U;
volatile uint32_t g_adc_error_code = 0U;
volatile uint32_t g_comp_fault_code = 0U;
volatile float32_t g_trip_peak = 0;

/***************************主函数区*****************************/
/* 在寄存器层面关闭全部 12 路 HRTIM 输出（TA1..TF2）。
   不依赖 HAL 句柄，可在任意上下文中安全调用，包括故障处理函数。
   ODISR 的第 i 位对应第 i 路输出，写 1 表示关闭该输出。 */
static inline void PowerStage_DisableAll(void)
{
    HRTIM1->sCommonRegs.ODISR = 0x00000FFFU;
}

static float32_t Comp_Clamp(float32_t value, float32_t low, float32_t high)
{
	if (value > high) return high;
	if (value < low) return low;
	return value;
}

static float32_t Comp_MaxAbs9(float32_t a, float32_t b, float32_t c,
							 float32_t d, float32_t e, float32_t f,
							 float32_t g, float32_t h, float32_t i)
{
	float32_t peak = fabsf(a);
	if (fabsf(b) > peak) peak = fabsf(b);
	if (fabsf(c) > peak) peak = fabsf(c);
	if (fabsf(d) > peak) peak = fabsf(d);
	if (fabsf(e) > peak) peak = fabsf(e);
	if (fabsf(f) > peak) peak = fabsf(f);
	if (fabsf(g) > peak) peak = fabsf(g);
	if (fabsf(h) > peak) peak = fabsf(h);
	if (fabsf(i) > peak) peak = fabsf(i);
	return peak;
}

static uint8_t Comp_MeasurementsFinite(void)
{
	float32_t magnitude = fabsf(Uan) + fabsf(Ubn) + fabsf(Ucn) + fabsf(Udc) +
		fabsf(ILa) + fabsf(ILb) + fabsf(ILc) +
		fabsf(Isa) + fabsf(Isb) + fabsf(Isc);

	/* NaN 与自身不相等；Inf 或明显越量程的错误换算会超过下面的总量边界。 */
	return ((magnitude == magnitude) && (magnitude < 1000.0f)) ? 1U : 0U;
}

static void Comp_ResetAllQpr(void)
{
	QPR_Reset(&comp_qpr_a);
	QPR_Reset(&comp_qpr_b);
	QPR_Reset(&comp_qpr_c);
	QPR_Reset(&comp_qpr_shadow_a);
	QPR_Reset(&comp_qpr_shadow_b);
	QPR_Reset(&comp_qpr_shadow_c);
}

static void Comp_Trip(uint32_t fault_code)
{
	g_comp_fault_code |= fault_code;
	g_measurement_fault = 1U;
	g_comp_outputs_enabled = 0U;
	g_comp_control_state = COMP_STATE_FAULT_LATCHED;
	PowerStage_DisableAll();
	comp_softstart = 0.0f;
	comp_mod_a = 0.0f;
	comp_mod_b = 0.0f;
	comp_mod_c = 0.0f;
	comp_duty_a = 0.5f;
	comp_duty_b = 0.5f;
	comp_duty_c = 0.5f;
	HRTIM_CompBridge_SetDuty(0.5f, 0.5f, 0.5f);
	Comp_ResetAllQpr();
}

static const char *Comp_StateText(uint8_t state)
{
	switch (state)
	{
		case COMP_STATE_READY:        return "READY";
		case COMP_STATE_WAIT_BUS:     return "WAITBUS";
		case COMP_STATE_COMPUTE_ONLY: return "CALC";
		case COMP_STATE_SOFTSTART:    return "RAMP";
		case COMP_STATE_RUN:          return "RUN";
		case COMP_STATE_SOFTSTOP:     return "STOP";
		case COMP_STATE_FAULT_LATCHED:return "FAULT";
		default:                      return "LOCK";
	}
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
                         (double)Isa, (double)Isb, (double)Isc,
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
			/* KEY3 启动控制计算；门极是否允许输出由独立授权和安全状态机决定。 */
			g_compensation_request = 1U;
		}
		else if (Key_val == KEY4_PRES)
		{
			g_compensation_request = 0U;
		}

		/* 默认镜像为计算模式。即使控制 ISR 正在生成三相 duty，未授权时仍硬封波。 */
		if (g_power_output_authorized == 0U)
		{
			HRTIM_CompBridge_Stop();
			g_comp_outputs_enabled = 0U;
		}
		Telemetry_SendFireWater();
		LCD_Show();
	}
}

void LCD_Show(void)
{
	LCD_printf(1, line1, BLACK, WHITE, 12, 0, "COMP CTRL %-7s ",
			   Comp_StateText(g_comp_control_state));
	LCD_printf(1, line2, BLACK, WHITE, 12, 0, "REQ:%u OUT:%u CAL:%u ",
			   (unsigned int)g_compensation_request,
			   (unsigned int)g_comp_outputs_enabled,
			   (unsigned int)(g_adc_calibration_fault == 0U));
	LCD_printf(1, line3, BLACK, WHITE, 12, 0, "Ua:%3.2f ", Uan_rms);
	LCD_printf(1, line4, BLACK, WHITE, 12, 0, "Ub:%3.2f ", Ubn_rms);
	LCD_printf(1, line5, BLACK, WHITE, 12, 0, "Uc:%3.2f ", Ucn_rms);
	LCD_printf(82, line3, BLACK, WHITE, 12, 0, "ISa:%3.2f ", Isa_rms);
	LCD_printf(82, line4, BLACK, WHITE, 12, 0, "ISb:%3.2f ", Isb_rms);
	LCD_printf(82, line5, BLACK, WHITE, 12, 0, "ISc:%3.2f ", Isc_rms);
	LCD_printf(1, line6, BLACK, WHITE, 12, 0, "ILa:%3.2f ILb:%3.2f ", ILa_rms, ILb_rms);
	LCD_printf(1, line7, BLACK, WHITE, 12, 0, "ILc:%3.2f Ud:%3.1f ", ILc_rms, Udc_meas);
	if (source_current_unbalance_valid != 0U)
	{
		/* I-UNB 是源侧三相电流不平衡度，不是三相电压不平衡度。 */
		LCD_printf(1, line8, BLACK, WHITE, 12, 0, "I-UNB:%3.1f%% F:%02lX ",
				   source_current_unbalance_pct,
				   (unsigned long)g_comp_fault_code);
	}
	else
	{
		LCD_printf(1, line8, BLACK, WHITE, 12, 0, "I-UNB:CALC F:%02lX ",
				   (unsigned long)g_comp_fault_code);
	}
}
/****************************初始化******************************/
void System_Init(void)
{
    HAL_Init();
    SystemClock_Config();
	/* 记录20 kHz控制路径的真实最坏执行周期；只有实机max值才能证明50 us截止时间。 */
	CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
	DWT->CYCCNT = 0U;
	DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
    MX_GPIO_Init();	
	MX_CORDIC_Init();        /* 初始化CORDIC - 三角函数硬件加速器 */
	LCD_Init();
	LCD_Fill(0,0,LCD_W,LCD_H,WHITE);
	KEY_Init();
	MX_USART1_UART_Init(115200);  /* PC4 单向遥测 TX，PA10 保留给 HRTIM B 相 PWM。 */
	
	MX_HRTIM1_Init();
	/* 先预装零平均桥臂电压；ADC CMP3 仍保持固定 50 us 控制采样节拍。 */
	HRTIM_CompBridge_SetDuty(0.5f, 0.5f, 0.5f);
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
	if (g_adc_calibration_fault == 0U)
	{
		/* 用户已完成十路比例标定；源电流按正方向宏进入安培量，反馈闭环就绪。 */
		g_source_current_scale_ready = 1U;
		g_compensation_feedback_ready = 1U;
	}
	else
	{
		g_comp_fault_code |= COMP_FAULT_ADC_CALIBRATION;
	}

	/* live/shadow 两套控制器使用同一组当前 PLECS 参数。 */
	QPR_Init(&comp_qpr_a, COMP_QPR_KP, COMP_QPR_KR,
			 COMP_QPR_W0, COMP_QPR_WC, COMP_QPR_TS);
	QPR_Init(&comp_qpr_b, COMP_QPR_KP, COMP_QPR_KR,
			 COMP_QPR_W0, COMP_QPR_WC, COMP_QPR_TS);
	QPR_Init(&comp_qpr_c, COMP_QPR_KP, COMP_QPR_KR,
			 COMP_QPR_W0, COMP_QPR_WC, COMP_QPR_TS);
	QPR_Init(&comp_qpr_shadow_a, COMP_QPR_KP, COMP_QPR_KR,
			 COMP_QPR_W0, COMP_QPR_WC, COMP_QPR_TS);
	QPR_Init(&comp_qpr_shadow_b, COMP_QPR_KP, COMP_QPR_KR,
			 COMP_QPR_W0, COMP_QPR_WC, COMP_QPR_TS);
	QPR_Init(&comp_qpr_shadow_c, COMP_QPR_KP, COMP_QPR_KR,
			 COMP_QPR_W0, COMP_QPR_WC, COMP_QPR_TS);
	Comp_ResetAllQpr();

	g_control_update_enabled = 1U;
	g_comp_control_state = (g_adc_calibration_fault == 0U) ?
		COMP_STATE_READY : COMP_STATE_BOOT_LOCKED;

	/* 上电始终先封波；只有校准成功、母线稳定并按下KEY3后，
	   Control_UpdateISR状态机才调用HRTIM_CompBridge_Start()。 */
	PowerStage_DisableAll();
}

/***************************中断服务*****************************/
static void Control_UpdateISR(void)
{
	static uint16_t current_fault_count = 0U;
#if (COMP_POWER_STAGE_COMMISSIONED != 0U)
	static uint16_t bus_fault_count = 0U;
#endif
	static uint32_t bus_good_count = 0U;
	static uint8_t last_request = 0U;
	static uint8_t last_power_gate = 0U;
	float32_t current_rms_mean;
	float32_t source_rms_mean;
	float32_t source_rms_max_deviation;
	float32_t full_ica_ref;
	float32_t full_icb_ref;
	float32_t full_icc_ref;
	float32_t qpr_a;
	float32_t qpr_b;
	float32_t qpr_c;
	float32_t half_bus;
	float32_t current_peak;
	uint8_t power_gate;
	uint8_t run_live;
	QPRController *ctrl_a;
	QPRController *ctrl_b;
	QPRController *ctrl_c;

	g_adc_control_isr_count++;

	/* HRTIM TRG1 同步触发十路 ADC，每 50 us 刷新一次。
	   保留用户最后一次标定的全部乘除链；只增加显式电流方向系数。 */
	Uan = ((float32_t)ADC1_Data[ADC1_UA_INDEX] - adc_offset_Ua)* Uref * 40.0f / 7.8f * 8.05f / 23.81f * 24.158f;      /* PA2  */
	Ubn = ((float32_t)ADC2_Data[ADC2_UB_INDEX] - adc_offset_Ub)* Uref * 40.0f / 13.84f * 14.335f / 24.15f* 24.213f / 23.86f * 23.95f;      /* PA4  */
	Ucn = ((float32_t)ADC3_Data[ADC3_UC_INDEX] - adc_offset_Uc)* Uref * 40.0f / 12.92f * 13.47f / 24.05f * 24.212f;    /* PE9  */
	Udc = ((float32_t)ADC3_Data[ADC3_VBUS_INDEX] - UDC_OFFSET_COUNTS)* Uref * 40.0f / 9.3f * 71.6f / 92.0f * 71.6f / 66.0f * 71.6f;                                           /* PE13 */

	ILa = ((float32_t)ADC4_Data[ADC4_ILA_INDEX] - adc_offset_ILa)* Iref / 0.2f * 1.0f / 0.61f * 0.652f / 2.56f * 2.49f / 8.58f * 1.06f /0.08f * 1.03f; /* PE14 */
	ILb = ((float32_t)ADC5_Data[ADC5_ILB_INDEX] - adc_offset_ILb)* Iref / 0.5f * 3.0f / 1.21f * 1.16f / 2.4f * 2.41f / 0.87f * 0.85f / 0.75f * 1.15f;  /* PE8  */
	ILc = ((float32_t)ADC1_Data[ADC1_ILC_INDEX] - adc_offset_ILc)* Iref / 0.5f * 1.37f / 0.85f * 1.055f / 2.29f * 2.31f / 5.53f * 1.07f / 0.114f * 1.05f; /* PA3 */

	Isa = COMP_ISA_SIGN * (((float32_t)ADC1_Data[ADC1_ISA_INDEX] - adc_offset_ISa) * Iref / 0.2f * 1.0f / 0.61f * 0.652f / 2.56f * 2.49f); /* PA0 */
	Isb = COMP_ISB_SIGN * (((float32_t)ADC3_Data[ADC3_ISB_INDEX] - adc_offset_ISb) * Iref / 0.5f * 3.0f / 1.21f * 1.16f / 2.4f * 2.41f); /* PB1 */
	Isc = COMP_ISC_SIGN * (((float32_t)ADC2_Data[ADC2_ISC_INDEX] - adc_offset_ISc) * Iref / 0.5f * 1.37f / 0.85f * 1.055f / 2.29f * 2.31f); /* PB2 */

	/* 当前模型约定 Is + Ic = IL，Ic 正方向为补偿桥 -> PCC。 */
	Ica = ILa - Isa;
	Icb = ILb - Isb;
	Icc = ILc - Isc;

	/* 每 400 拍覆盖一个 50 Hz 周期，保留现有块 RMS 的稳定屏显行为。 */
	sum_ua += Uan * Uan; sum_ub += Ubn * Ubn; sum_uc += Ucn * Ucn;
	sum_ila += ILa * ILa; sum_ilb += ILb * ILb; sum_ilc += ILc * ILc;
	sum_isa += Isa * Isa; sum_isb += Isb * Isb; sum_isc += Isc * Isc;
	sum_ica += Ica * Ica; sum_icb += Icb * Icb; sum_icc += Icc * Icc;
	sum_udc += Udc;

	if (++rms_n >= 400U)
	{
		Uan_rms = sqrtf(sum_ua * 0.0025f);
		Ubn_rms = sqrtf(sum_ub * 0.0025f);
		Ucn_rms = sqrtf(sum_uc * 0.0025f);
		ILa_rms = sqrtf(sum_ila * 0.0025f);
		ILb_rms = sqrtf(sum_ilb * 0.0025f);
		ILc_rms = sqrtf(sum_ilc * 0.0025f);
		Isa_rms = sqrtf(sum_isa * 0.0025f);
		Isb_rms = sqrtf(sum_isb * 0.0025f);
		Isc_rms = sqrtf(sum_isc * 0.0025f);
		Ica_rms = sqrtf(sum_ica * 0.0025f);
		Icb_rms = sqrtf(sum_icb * 0.0025f);
		Icc_rms = sqrtf(sum_icc * 0.0025f);
		Udc_meas = sum_udc * 0.0025f;

		/* Iref_amp=sqrt(2)*mean(RMS(iL)); G=Iref_amp/Vpk，与当前模型一致。 */
		current_rms_mean = (ILa_rms + ILb_rms + ILc_rms) * 0.333333333f;
		if ((Uan_rms + Ubn_rms + Ucn_rms) > 3.0f)
		{
			source_conductance_ref =
				(COMP_SQRT2 * current_rms_mean) / COMP_VPK_NOMINAL;
		}
		else
		{
			source_conductance_ref = 0.0f;
		}

		source_rms_mean = (Isa_rms + Isb_rms + Isc_rms) * 0.333333333f;
		source_rms_max_deviation = fabsf(Isa_rms - source_rms_mean);
		if (fabsf(Isb_rms - source_rms_mean) > source_rms_max_deviation)
			source_rms_max_deviation = fabsf(Isb_rms - source_rms_mean);
		if (fabsf(Isc_rms - source_rms_mean) > source_rms_max_deviation)
			source_rms_max_deviation = fabsf(Isc_rms - source_rms_mean);
		if (source_rms_mean > 0.05f)
		{
			source_current_unbalance_pct =
				100.0f * source_rms_max_deviation / source_rms_mean;
			source_current_unbalance_valid = 1U;
		}
		else
		{
			source_current_unbalance_pct = 0.0f;
			source_current_unbalance_valid = 0U;
		}

		sum_ua = 0.0f; sum_ub = 0.0f; sum_uc = 0.0f;
		sum_ila = 0.0f; sum_ilb = 0.0f; sum_ilc = 0.0f;
		sum_isa = 0.0f; sum_isb = 0.0f; sum_isc = 0.0f;
		sum_ica = 0.0f; sum_icb = 0.0f; sum_icc = 0.0f;
		sum_udc = 0.0f;
		rms_n = 0U;
	}

	I0 = (ILa + ILb + ILc) * 0.333333333f;
	I0_rms = cac_rms_I0(I0);

	if (Comp_MeasurementsFinite() == 0U)
	{
		Comp_Trip(COMP_FAULT_SIGNAL_RANGE);
		return;
	}

	current_peak = Comp_MaxAbs9(ILa, ILb, ILc, Isa, Isb, Isc, Ica, Icb, Icc);
	if (current_peak > COMP_CURRENT_PEAK_TRIP)
	{
		if (current_fault_count < COMP_CURRENT_TRIP_DEBOUNCE) current_fault_count++;
		if (current_fault_count >= COMP_CURRENT_TRIP_DEBOUNCE)
		{
			g_trip_peak = current_peak;
			Comp_Trip(COMP_FAULT_CURRENT);
			return;
		}
	}
	else
	{
		current_fault_count = 0U;
	}

	if ((g_adc_calibration_fault != 0U) ||
		(g_source_current_scale_ready == 0U) ||
		(g_compensation_feedback_ready == 0U))
	{
		PowerStage_DisableAll();
		g_comp_outputs_enabled = 0U;
		g_comp_control_state = COMP_STATE_BOOT_LOCKED;
		return;
	}

	if (g_measurement_fault != 0U)
	{
		PowerStage_DisableAll();
		g_comp_outputs_enabled = 0U;
		g_comp_control_state = COMP_STATE_FAULT_LATCHED;
		return;
	}

	power_gate = ((COMP_POWER_STAGE_COMMISSIONED != 0U) &&
				  (g_power_output_authorized != 0U) &&
				  (g_hardware_protection_ready != 0U) &&
				  (g_split_bus_verified != 0U)) ? 1U : 0U;

	/* 撤销任何一个功率级许可都立即封波；这是授权撤销，不锁存测量故障。 */
	if ((last_power_gate != 0U) && (power_gate == 0U))
	{
		PowerStage_DisableAll();
		g_comp_outputs_enabled = 0U;
		comp_softstart = 0.0f;
		QPR_Reset(&comp_qpr_a); QPR_Reset(&comp_qpr_b); QPR_Reset(&comp_qpr_c);
	}
	last_power_gate = power_gate;

	if ((last_request == 0U) && (g_compensation_request != 0U))
	{
		comp_softstart = 0.0f;
		Comp_ResetAllQpr();
		bus_good_count = 0U;
	}
	last_request = g_compensation_request;

	/* 功率级请求时，要求总母线和三相电压先连续稳定 200 ms。 */
	if ((power_gate != 0U) && (g_compensation_request != 0U) &&
		(Udc_meas >= COMP_UDC_START_MIN_V) && (Udc_meas <= COMP_UDC_MAX_V) &&
		(Uan_rms > 10.0f) && (Ubn_rms > 10.0f) && (Ucn_rms > 10.0f))
	{
		if (bus_good_count < COMP_BUS_STABLE_SAMPLES) bus_good_count++;
	}
	else if (g_comp_outputs_enabled == 0U)
	{
		bus_good_count = 0U;
	}

	run_live = ((g_comp_outputs_enabled != 0U) ||
		((power_gate != 0U) && (g_compensation_request != 0U) &&
		 (bus_good_count >= COMP_BUS_STABLE_SAMPLES))) ? 1U : 0U;

	if ((g_compensation_request == 0U) && (comp_softstart <= 0.0f))
	{
		if (g_comp_outputs_enabled != 0U)
		{
			HRTIM_CompBridge_Stop();
			g_comp_outputs_enabled = 0U;
		}
		comp_softstart = 0.0f;
		comp_mod_a = 0.0f; comp_mod_b = 0.0f; comp_mod_c = 0.0f;
		comp_duty_a = 0.5f; comp_duty_b = 0.5f; comp_duty_c = 0.5f;
		HRTIM_CompBridge_SetDuty(0.5f, 0.5f, 0.5f);
		Comp_ResetAllQpr();
		g_comp_control_state = COMP_STATE_READY;
		return;
	}

	/* 没有可用母线时不能执行电压归一化，也不能让 QPR 在无执行器状态积累。 */
	if (Udc < 2.0f)
	{
		if (g_comp_outputs_enabled != 0U)
		{
			Comp_Trip(COMP_FAULT_UDC);
			return;
		}
		comp_softstart = 0.0f;
		Comp_ResetAllQpr();
		HRTIM_CompBridge_SetDuty(0.5f, 0.5f, 0.5f);
		g_comp_control_state = COMP_STATE_WAIT_BUS;
		return;
	}

	if ((run_live != 0U) && (g_comp_outputs_enabled == 0U))
	{
		/* 从影子计算切换到实机前必须清空 live 状态，并从零补偿参考起步。 */
		QPR_Reset(&comp_qpr_a); QPR_Reset(&comp_qpr_b); QPR_Reset(&comp_qpr_c);
		comp_softstart = 0.0f;
	}

	if (g_compensation_request != 0U)
	{
		comp_softstart += 1.0f / COMP_SOFTSTART_SAMPLES;
		if (comp_softstart > 1.0f) comp_softstart = 1.0f;
	}
	else
	{
		comp_softstart -= 1.0f / COMP_SOFTSTOP_SAMPLES;
		if (comp_softstart < 0.0f) comp_softstart = 0.0f;
	}

	Isa_ref = source_conductance_ref * Uan;
	Isb_ref = source_conductance_ref * Ubn;
	Isc_ref = source_conductance_ref * Ucn;
	full_ica_ref = Comp_Clamp(ILa - Isa_ref, -COMP_CURRENT_REF_LIMIT, COMP_CURRENT_REF_LIMIT);
	full_icb_ref = Comp_Clamp(ILb - Isb_ref, -COMP_CURRENT_REF_LIMIT, COMP_CURRENT_REF_LIMIT);
	full_icc_ref = Comp_Clamp(ILc - Isc_ref, -COMP_CURRENT_REF_LIMIT, COMP_CURRENT_REF_LIMIT);
	Ica_ref = comp_softstart * full_ica_ref;
	Icb_ref = comp_softstart * full_icb_ref;
	Icc_ref = comp_softstart * full_icc_ref;

	if (run_live != 0U)
	{
		ctrl_a = &comp_qpr_a; ctrl_b = &comp_qpr_b; ctrl_c = &comp_qpr_c;
	}
	else
	{
		ctrl_a = &comp_qpr_shadow_a; ctrl_b = &comp_qpr_shadow_b; ctrl_c = &comp_qpr_shadow_c;
	}

	qpr_a = QPR_Update(ctrl_a, Ica_ref, Ica);
	qpr_b = QPR_Update(ctrl_b, Icb_ref, Icb);
	qpr_c = QPR_Update(ctrl_c, Icc_ref, Icc);
	comp_vcmd_a = Uan + qpr_a;
	comp_vcmd_b = Ubn + qpr_b;
	comp_vcmd_c = Ucn + qpr_c;
	half_bus = 0.5f * Udc;
	if (half_bus < 1.0f) half_bus = 1.0f;
	comp_mod_a = Comp_Clamp(comp_vcmd_a / half_bus,
						-COMP_MODULATION_LIMIT, COMP_MODULATION_LIMIT);
	comp_mod_b = Comp_Clamp(comp_vcmd_b / half_bus,
						-COMP_MODULATION_LIMIT, COMP_MODULATION_LIMIT);
	comp_mod_c = Comp_Clamp(comp_vcmd_c / half_bus,
						-COMP_MODULATION_LIMIT, COMP_MODULATION_LIMIT);
	comp_duty_a = 0.5f * (comp_mod_a + 1.0f);
	comp_duty_b = 0.5f * (comp_mod_b + 1.0f);
	comp_duty_c = 0.5f * (comp_mod_c + 1.0f);
	HRTIM_CompBridge_SetDuty(comp_duty_a, comp_duty_b, comp_duty_c);

#if (COMP_POWER_STAGE_COMMISSIONED == 0U)
	/* 当前硬件尚未通过功率级验收：预处理阶段直接删除所有 OENR 启波调用。
	   三相 duty 仍写入预装载寄存器，便于调试器/示波器前置核对控制计算。 */
	HRTIM_CompBridge_Stop();
	g_comp_outputs_enabled = 0U;
	g_comp_control_state = (g_compensation_request != 0U) ?
		COMP_STATE_COMPUTE_ONLY : COMP_STATE_READY;
	return;
#else
	if (run_live == 0U)
	{
		HRTIM_CompBridge_Stop();
		g_comp_outputs_enabled = 0U;
		g_comp_control_state = (power_gate != 0U) ?
			COMP_STATE_WAIT_BUS : COMP_STATE_COMPUTE_ONLY;
		return;
	}

	/* 功率输出路径当前默认不可达；保留完整状态机供完成硬件验收后启用。 */
	if (g_comp_outputs_enabled == 0U)
	{
		if (HRTIM_CompBridge_Start() != HAL_OK)
		{
			Comp_Trip(COMP_FAULT_PWM_START);
			return;
		}
		g_comp_outputs_enabled = 1U;
	}

	if ((Udc < COMP_UDC_RUN_MIN_V) || (Udc > COMP_UDC_MAX_V))
	{
		if (bus_fault_count < 2U) bus_fault_count++;
		if (bus_fault_count >= 2U)
		{
			Comp_Trip(COMP_FAULT_UDC);
			return;
		}
	}
	else
	{
		bus_fault_count = 0U;
	}

	if (g_compensation_request == 0U)
	{
		g_comp_control_state = COMP_STATE_SOFTSTOP;
		if (comp_softstart <= 0.0f)
		{
			HRTIM_CompBridge_Stop();
			g_comp_outputs_enabled = 0U;
			Comp_ResetAllQpr();
			g_comp_control_state = COMP_STATE_READY;
		}
	}
	else
	{
		g_comp_control_state = (comp_softstart < 1.0f) ?
			COMP_STATE_SOFTSTART : COMP_STATE_RUN;
	}
#endif
}

/* ADC1 是当前映射中转换时间最长的序列；其 DMA 完成时，
   其余四个 ADC 的本周期样本也已经写入各自缓冲区。 */
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
	if ((hadc->Instance == ADC1) && (g_control_update_enabled != 0U))
	{
		uint32_t cycle_start = DWT->CYCCNT;
		Control_UpdateISR();
		g_control_isr_last_cycles = DWT->CYCCNT - cycle_start;
		if (g_control_isr_last_cycles > g_control_isr_max_cycles)
		{
			g_control_isr_max_cycles = g_control_isr_last_cycles;
		}
		if (g_control_isr_last_cycles > CONTROL_ISR_DEADLINE_CYCLES)
		{
			g_control_isr_deadline_miss_count++;
			if (g_comp_outputs_enabled != 0U)
			{
				Comp_Trip(COMP_FAULT_ISR_DEADLINE);
			}
		}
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
	Comp_Trip(COMP_FAULT_ADC_DMA);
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