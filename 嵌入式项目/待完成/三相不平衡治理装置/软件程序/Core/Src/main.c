#include "main.h"

/***************************函数声明*****************************/
void System_Init(void);
void SystemClock_Config(void);
void LCD_Show(void);
static void Telemetry_SendFireWater(void);

/***************************宏定义*******************************/
#define CONTROL_ISR_FREQ_HZ 20000.0f  /* TIM3 控制中断频率 */
#define INV_FREQ_MIN_HZ     20.0f     /* 调频模式频率下限 */
#define INV_FREQ_MAX_HZ     100.0f    /* 调频模式频率上限 */
#define INV_FREQ_STEP_HZ    1.0f      /* 调频模式单步步进 */
#define INV_FREQ_DEFAULT_HZ 50.0f     /* 默认输出频率 */

/* 母线霍尔电压传感器的中点偏置(counts)：实测标定值。
   该偏置不能开机自动校准——自取电架构下 MCU 上电时母线已被体二极管
   预充带电，且直流平均不掉，自动校会把真实母线电压误当偏置扣除。
   重新标定方法：传感器原边断开(输入确认为0V)时读 ADC 原始值，填到这里。 */
#define UDC_OFFSET_COUNTS   1996.0f

/* 三相电压源控制参数（对应仿真 SrcCtrl CScript，参数为仿真整定值）：
   三桥臂+分裂电容中点接N拓扑；KEY3 开桥臂后纯前馈运行(DC_AC_State=1)，
   KEY1 叠加电压校正与虚拟电阻(DC_AC_State=2)——同 CScript 的 enable 语义 */
#define VSRC_VPK_TARGET   33.941125f  /* 目标相电压峰值 = 24Vrms × √2 */
#define VSRC_KP           0.04f   /* 电压比例校正增益（仿真 SrcKpV） */
#define VSRC_RDAMP        0.6f    /* 虚拟电阻阻尼 [Ω]（仿真 SrcRdamp） */
#define VSRC_M_LIMIT      0.95f   /* 调制比限幅（给死区/最小脉宽留余量） */
#define VSRC_VDC_SUPPLY   80.0f   /* 模拟源直流供电电压（台式源设定值），改供电电压时同步改这里。
                                     注意：PE13/Udc 通道属于治理装置侧的分裂电容母线，
                                     模拟源阶段没接东西，归一化必须用本常数而非实测 Udc。
                                     50V 试跑：本值改 50，且 VSRC_VPK_TARGET 须 ≤22(0.95×25) */

/* 软件过流保护阈值（二级保护；一级保护应为硬件 COMP+DAC->HRTIM FAULT） */
#define VSRC_VRMS_REF          24.0f
#define VSRC_RMS_PI_KP         0.02f
#define VSRC_RMS_PI_KI         0.04f
#define VSRC_RMS_PI_OUT_MAX    2.5f
#define VSRC_RMS_PI_OUT_MIN   -3.0f
#define VSRC_RMS_PI_UPDATE_BLOCKS 5U

#define IPHASE_PEAK_LIMIT  10.0f   /* 每相瞬时值跳闸阈值 [A]。!!! 务必按你的硬件额定值设置 !!! */
#define OC_TRIP_DEBOUNCE   2u     /* 锁存前需连续超限的节拍数（用于滤除噪声尖峰） */

/* VOFA FireWater：Uan,Ubn,Ucn,心跳。3ms 周期约 333Hz，115200 baud 留有余量。 */
#define TELEMETRY_BAUDRATE  115200U
#define TELEMETRY_PERIOD_MS 3U

/***************************变量定义*****************************/
/* ---- ADC DMA 缓冲与换算系数 ---- */
uint32_t ADC1_Data[ADC1_BUFFER_SIZE] = {0};
uint32_t ADC2_Data[ADC2_BUFFER_SIZE] = {0};
uint32_t ADC3_Data[ADC3_BUFFER_SIZE] = {0};
uint32_t ADC4_Data[ADC4_BUFFER_SIZE] = {0};
uint32_t ADC5_Data[ADC5_BUFFER_SIZE] = {0};

float32_t Uref = 0.00080586f, Iref = 0.00080586f;   /* 0.00080586 = 3.3f/4095 */

/* ---- 测量结果：瞬时值（供控制/保护使用，每 50µs 刷新） ---- */
float32_t Uan = 0, Ubn = 0, Ucn = 0;   /* 三相相电压(对N) [V] */
float32_t ISa = 0, ISb = 0, ISc = 0;   /* 三相源电流 [A] */
float32_t ILa = 0, ILb = 0, ILc = 0;   /* 三相负载电流 [A]（换算暂未接入，屏显为0） */
float32_t Udc = 0;                     /* 母线电压瞬时值 [V] */
float32_t I0 = 0.0f;                   /* 零序电流 = (ISa+ISb+ISc)/3 */
float32_t I0_rms = 0.0f;

/* ---- 测量结果：仪表式块RMS显示值（每 400 拍=20ms=一个工频周期结算一次，
   稳态下每块覆盖整周期、块块结果相同，屏显读数稳定，便于校准；
   结构与 2024省赛A题 工程一致） ---- */
float32_t Uan_rms = 0, Ubn_rms = 0, Ucn_rms = 0;
float32_t ISa_rms = 0, ISb_rms = 0, ISc_rms = 0;
float32_t Udc_meas = 0;                /* 母线电压 20ms 块平均值 [V] */

static float32_t sum_ua = 0, sum_ub = 0, sum_uc = 0;    /* 块RMS平方累加器 */
static float32_t sum_isa = 0, sum_isb = 0, sum_isc = 0;
static float32_t sum_udc = 0;                            /* 母线块平均累加器 */
static uint16_t  rms_n = 0;                              /* 块内采样计数 */
static float32_t vpk_ramp = 0;                           /* 软启动幅值斜坡：开机 0→目标约200ms，停机/故障清零 */

/* Common RMS PI output is a Vpeak correction to VSRC_VPK_TARGET. */
static PI_CTRL_DATA_DEF vsrc_rms_pi;
static float32_t vsrc_vpk_cmd = VSRC_VPK_TARGET;
static float32_t vsrc_rms_avg_sum = 0.0f;
static uint8_t vsrc_rms_outer_active = 0U;
static uint8_t vsrc_rms_outer_div = 0U;

/* ADC1 DMA transfer complete releases one coherent HRTIM-triggered sample set. */
static volatile uint8_t g_control_update_enabled = 0U;
volatile uint32_t g_adc_control_isr_count = 0U;

/* ---- 遥测状态：LCD 上 TX 持续递增且 E/H 为 0 才表示固件发送链路正常 ---- */
volatile uint32_t g_telemetry_tx_ok = 0U;
volatile uint32_t g_telemetry_tx_error = 0U;
volatile uint32_t g_telemetry_hw_error = 0U;

/* ---- 按键与运行模式 ---- */
volatile uint16_t Mode = 0;
uint16_t Key_val = 0;
volatile uint16_t DC_AC_State = 0;
volatile uint16_t AC_DC_State = 0;

/* ---- 步进调频（开环 SPWM 相位发生器） ---- */
float32_t Add_theta;
float32_t theta = 0;                   /* 注意：亦被 pfc/svpwm 算法库 extern 引用 */
float32_t current_freq = INV_FREQ_DEFAULT_HZ;
volatile float32_t angle = CONTROL_ISR_FREQ_HZ / INV_FREQ_DEFAULT_HZ;
float32_t cos_vol;                     /* 被 hrtim_spwm.c 的 SPWMx_Out 引用，勿删 */
float32_t sin_theta, cos_theta;        /* 被 pfc/svpwm 算法库 extern 引用，勿删 */

/* ---- 保护状态 ---- */
volatile uint8_t g_power_fault = 0;    /* 过流锁存标志：置位后所有 PWM 保持关闭直到 MCU 复位 */
volatile float32_t g_trip_peak = 0;    /* 跳闸瞬间三相电流最大绝对值 [A]，屏显定位跳闸原因 */

/***************************主函数区*****************************/
static inline float32_t clampf(float32_t x, float32_t min, float32_t max)
{
    if (x < min) return min;
    if (x > max) return max;
    return x;
}

static void Vsrc_RmsOuter_Reset(void)
{
    PI_Init(&vsrc_rms_pi, VSRC_RMS_PI_KP, VSRC_RMS_PI_KI,
            VSRC_RMS_PI_OUT_MAX, VSRC_RMS_PI_OUT_MIN);

    vsrc_vpk_cmd = VSRC_VPK_TARGET;
    vsrc_rms_avg_sum = 0.0f;
    vsrc_rms_outer_active = 0U;
    vsrc_rms_outer_div = 0U;
}

/* 在寄存器层面关闭全部 12 路 HRTIM 输出（TA1..TF2）。 
   不依赖 HAL 句柄，可在任意上下文中安全调用，包括故障处理函数。
   ODISR 的第 i 位对应第 i 路输出，写 1 表示关闭该输出。 */
static inline void PowerStage_DisableAll(void)
{
    HRTIM1->sCommonRegs.ODISR = 0x00000FFFU;
}

/*
 * 仅从主循环发送，不能放进 20kHz 控制中断。
 * FireWater 固定四通道：Uan,Ubn,Ucn,心跳，以 \r\n 结束。
 * 心跳在 0.00~0.99 循环，即使功率桥未启动也能证明串口链路正在工作。
 */
static void Telemetry_SendFireWater(void)
{
    static uint32_t last_tx_ms = 0U;
    uint32_t now_ms = HAL_GetTick();
    float32_t heartbeat;
    char frame[64];
    int frame_len;
    HAL_StatusTypeDef tx_status;

    if ((uint32_t)(now_ms - last_tx_ms) < TELEMETRY_PERIOD_MS)
    {
        return;
    }
    last_tx_ms = now_ms;

    heartbeat = (float32_t)(g_telemetry_tx_ok % 100U) * 0.01f;
    frame_len = snprintf(frame, sizeof(frame), "%.2f,%.2f,%.2f,%.2f\r\n",
                         (double)Uan, (double)Ubn, (double)Ucn,
                         (double)heartbeat);
    if ((frame_len <= 0) || ((uint32_t)frame_len >= sizeof(frame)))
    {
        g_telemetry_tx_error++;
        return;
    }

    tx_status = HAL_UART_Transmit(&huart1, (uint8_t *)frame,
                                  (uint16_t)frame_len, 5U);
    if (tx_status == HAL_OK)
    {
        g_telemetry_tx_ok++;
    }
    else
    {
        g_telemetry_tx_error++;
    }
}

int main(void)
{
    System_Init();
		
//	GPIO_Test_Init();
	

	while (1)
    {	
		Key_val = KEY_Scan(1);	
		if(Key_val == KEY2_PRES)
		{
			/* 切模式前先进安全态：关全部桥臂、清运行状态。
			   否则切走后原模式的桥臂停不下来（急停要绕回原模式才能按 KEY4） */
			PowerStage_DisableAll();
			DC_AC_State = 0;
			AC_DC_State = 0;
			Mode++;
			Mode%=3;
		}

		switch(Mode)
		{
			case 0:    //逆变模式：KEY3开桥臂(开环) KEY1合校正(闭环) KEY5回开环 KEY4停机
				if(Key_val == KEY1_PRES)
				{
					if (DC_AC_State != 0)      /* 桥臂已开才允许合校正，防止屏显与实际不符 */
						DC_AC_State = 2;
				}
				else if(Key_val == KEY5_PRES)
				{
					if (DC_AC_State != 0)
						DC_AC_State = 1;
				}
				else if(Key_val == KEY3_PRES)
				{
					if (g_power_fault) break;  /* 过流故障已锁存：禁止复启，断电排查后复位再用 */
					DC_AC_State = 1;           /* 每次开机强制从纯开环起步（安全台阶） */
					HAL_HRTIM_WaveformOutputStart(&hhrtim1,HRTIM_OUTPUT_TE1|HRTIM_OUTPUT_TE2);	
					HAL_HRTIM_WaveformOutputStart(&hhrtim1,HRTIM_OUTPUT_TA1|HRTIM_OUTPUT_TA2);
					HAL_HRTIM_WaveformOutputStart(&hhrtim1,HRTIM_OUTPUT_TB1|HRTIM_OUTPUT_TB2);	
					
				}
				else if(Key_val == KEY4_PRES)
				{
					DC_AC_State = 0;
					HAL_HRTIM_WaveformOutputStop(&hhrtim1, HRTIM_OUTPUT_TE1|HRTIM_OUTPUT_TE2);
					HAL_HRTIM_WaveformOutputStop(&hhrtim1, HRTIM_OUTPUT_TA1|HRTIM_OUTPUT_TA2);
					HAL_HRTIM_WaveformOutputStop(&hhrtim1, HRTIM_OUTPUT_TB1|HRTIM_OUTPUT_TB2); 
				}
			break;	
							
			case 1:    //整流输入能量回馈模式
				if(Key_val == KEY1_PRES) 
					AC_DC_State = 2;
				else if(Key_val == KEY5_PRES) 
					AC_DC_State = 1;
				if(Key_val == KEY3_PRES)
				{
					if (g_power_fault) break;  /* 过流故障已锁存：禁止复启 */
					AC_DC_State = 1;
					HAL_HRTIM_WaveformOutputStart(&hhrtim1,HRTIM_OUTPUT_TC1|HRTIM_OUTPUT_TC2);	
					HAL_HRTIM_WaveformOutputStart(&hhrtim1,HRTIM_OUTPUT_TD1|HRTIM_OUTPUT_TD2);
					HAL_HRTIM_WaveformOutputStart(&hhrtim1,HRTIM_OUTPUT_TF1|HRTIM_OUTPUT_TF2);	
				}
				else if(Key_val == KEY4_PRES) 
				{
					AC_DC_State = 0;
					HAL_HRTIM_WaveformOutputStop(&hhrtim1, HRTIM_OUTPUT_TC1|HRTIM_OUTPUT_TC2);
					HAL_HRTIM_WaveformOutputStop(&hhrtim1, HRTIM_OUTPUT_TD1|HRTIM_OUTPUT_TD2);
					HAL_HRTIM_WaveformOutputStop(&hhrtim1, HRTIM_OUTPUT_TF1|HRTIM_OUTPUT_TF2);	
				}
			break;

			case 2:    //调频模式：KEY3 +1Hz，KEY4 -1Hz
				if(Key_val == KEY3_PRES){}
					
				else if(Key_val == KEY4_PRES){}
					
			break;
		}	
		Telemetry_SendFireWater();
		LCD_Show();
	}
}

void LCD_Show(void)
{	
	LCD_printf(1, line1, BLACK, WHITE, 12, 0, "Mode: %d   ", Mode);	
	LCD_printf(75, line1, BLACK, WHITE, 12, 0, "TX:%03lu E:%02lu ",
			   (unsigned long)(g_telemetry_tx_ok % 1000U),
			   (unsigned long)(g_telemetry_tx_error % 100U));
	LCD_printf(1, line2, BLACK, WHITE, 12, 0, "DC_AC: %d   ", DC_AC_State);
	LCD_printf(75, line2, BLACK, WHITE, 12, 0, "F:%d %.1f ", g_power_fault, g_trip_peak);   /* 跳闸标志+跳闸峰值 */
	LCD_printf(1, line3, BLACK, WHITE, 12, 0, "Uan:%.2f   ",Uan_rms);
	LCD_printf(1, line4, BLACK, WHITE, 12, 0, "Ubn:%.2f   ",Ubn_rms);
	LCD_printf(1, line5, BLACK, WHITE, 12, 0, "Ucn:%.2f   ",Ucn_rms);

	LCD_printf(75, line3, BLACK, WHITE, 12, 0, "ISa:%.2f   ",ISa_rms);
	LCD_printf(75, line4, BLACK, WHITE, 12, 0, "ISb:%.2f   ",ISb_rms);
	LCD_printf(75, line5, BLACK, WHITE, 12, 0, "ISc:%.2f   ",ISc_rms);

	LCD_printf(1, line6, BLACK, WHITE, 12, 0, "ILa:%.2f   ",ILa);	
	LCD_printf(1, line7, BLACK, WHITE, 12, 0, "ILb:%.2f   ",ILb);	
	LCD_printf(1, line8, BLACK, WHITE, 12, 0, "ILc:%.2f   ",ILc);
	LCD_printf(75, line8, BLACK, WHITE, 12, 0, "T:%u H:%02lX ",
			   cordic_timeout_cnt,
			   (unsigned long)(g_telemetry_hw_error & 0xFFU));

	LCD_printf(75, line6, BLACK, WHITE, 12, 0, "Udc:%.2f   ",Udc_meas);
	LCD_printf(75, line7, BLACK, WHITE, 12, 0, "I0:%.2f   ",I0_rms);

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
	MX_USART1_UART_Init(TELEMETRY_BAUDRATE);  /* PC4 单向遥测 TX，PA10 保留给 HRTIM B 相 PWM。 */
	g_telemetry_hw_error = USART1_TelemetrySelfTest();
	
	MX_HRTIM1_Init();
//	HW_OCP_Init();            /* COMP4(PE7)+DAC3 阈值 -> HRTIM FLT2 逐周期过流保护(OCP) */
	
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

	HAL_ADC_Start_DMA(&hadc1, ADC1_Data, ADC1_BUFFER_SIZE);
	HAL_ADC_Start_DMA(&hadc2, ADC2_Data, ADC2_BUFFER_SIZE);
	HAL_ADC_Start_DMA(&hadc3, ADC3_Data, ADC3_BUFFER_SIZE);
	HAL_ADC_Start_DMA(&hadc4, ADC4_Data, ADC4_BUFFER_SIZE);
	HAL_ADC_Start_DMA(&hadc5, ADC5_Data, ADC5_BUFFER_SIZE);
	ADC_ControlSync_Enable();

	HRTIM_Counters_StartSync();

	/* HRTIM 触发已运行、DMA 缓冲开始刷新，此时逐路标定各信号的静态中点偏置
	   （每路约 0.31s，九路全校约 2.8s；不需要的通道可在函数里删行）。
	   失败的通道保持默认值 2048，并记录在 adc_offset_fail_mask 中。 */
	Board_CalibrateAdcOffsets();
	Vsrc_RmsOuter_Reset();
	g_control_update_enabled = 1U;
}

/***************************中断服务*****************************/
static void Control_UpdateISR(void)
{
	g_adc_control_isr_count++;
//		HAL_GPIO_WritePin(GPIOD, GPIO_PIN_6, GPIO_PIN_SET);     /* 中断耗时观测脚：GPIOD 时钟未开，写了也无效；要用先恢复 GPIO_Test_Init() */
//		if (HW_OCP_Tripped()) g_power_fault = 1;                 /* 硬件逐周期过流(COMP4->FLT2)：待 HW_OCP_Init 启用后解注释 */
		/* 过流故障已锁存：每拍强制封波，不自动恢复。注意不能 return——
		   采样/RMS/屏显必须继续运行，否则屏幕数字冻结、看起来像死机 */
		if (g_power_fault) { PowerStage_DisableAll(); }
		theta += Add_theta;
		if(theta >= value_2pi) theta -= value_2pi; 
		Add_theta = value_2pi / angle;
		
/************************* 电压采集（三相相电压 + 母线） *************************/
		/* HRTIM TRG1 同步触发全部 10 个 ADC rank，每 50µs 刷新一次。
		   注意先转 float 再减偏置：ADCx_Data 是无符号数，负半周时
		   "无符号减法"会下溢成天文数字，必须避免 */
		Uan = ((float)ADC1_Data[ADC1_UA_INDEX] - adc_offset_Ua) * Uref * 41.885f / 24.01f * 24.113f;    /* PA2  */
		Ubn = ((float)ADC2_Data[ADC2_UB_INDEX] - adc_offset_Ub) * Uref * 41.6953f / 24.13f * 23.919f;    /* PA4  */
		Ucn = ((float)ADC3_Data[ADC3_UC_INDEX] - adc_offset_Uc) * Uref * 41.6838f / 23.83f * 24.041f;    /* PE9  */
		Udc = ((float)ADC3_Data[ADC3_VBUS_INDEX] - UDC_OFFSET_COUNTS) * Uref * 40;
		
/************************* 三相电流采集（Is=源电流，IL=负载电流） *************************/
		ISa = ((float)ADC4_Data[ADC4_ISA_INDEX] - adc_offset_ISa) * Iref / 0.2f * 1.0f / 0.61f * 0.652f / 2.56f * 2.49f;    /* 源电流 Is_a, PE14 */
		ISb = ((float)ADC5_Data[ADC5_ISB_INDEX] - adc_offset_ISb) * Iref / 0.5f * 3.0f / 1.21f * 1.16f / 2.4f * 2.41f;    /* 源电流 Is_b, PE8  */
		ISc = ((float)ADC1_Data[ADC1_ISC_INDEX] - adc_offset_ISc) * Iref / 0.5f * 1.37f / 0.85f * 1.055f / 2.29f * 2.31f;    /* 源电流 Is_c, PA3  */

/************************* 三相电压源控制 *************************/
		/* 前馈调制波 + kp·电压误差校正 + 虚拟电阻阻尼（逐行对应仿真 SrcCtrl CScript）。
		   DC_AC_State：1=纯开环前馈(KEY3)  2=叠加校正与阻尼(KEY1)  0=停机不写CMP */
		if ((DC_AC_State != 0) && (g_power_fault == 0U))
		{
			float32_t sin_a, cos_a, sin_b, sin_c, vhalf, kp, rd;
			float32_t uref_a, uref_b, uref_c, ma, mb, mc;

			cordic_sin_cos_fast(theta, &sin_a, &cos_a);
			/* B/C 相用和差公式展开，只需一次 CORDIC：cos120°=-0.5, sin120°=0.8660254 */
			sin_b = -0.5f*sin_a - 0.8660254f*cos_a;      /* sin(θ-120°) */
			sin_c = -0.5f*sin_a + 0.8660254f*cos_a;      /* sin(θ+120°) */

			/* 软启动：幅值 200ms 线性爬坡到目标，抑制开机瞬间的 LC/电容涌流
			   （硬起步的涌流是"一开桥臂就跳过流"的常见原因） */
			if (vpk_ramp < VSRC_VPK_TARGET)
			{
				vpk_ramp += VSRC_VPK_TARGET * (1.0f / 4000.0f);   /* 4000拍 = 200ms */
				if (vpk_ramp > VSRC_VPK_TARGET) vpk_ramp = VSRC_VPK_TARGET;
			}

			/* The slow RMS loop adjusts peak reference only; this loop remains 20kHz. */
			{
				float32_t ramp_scale = vpk_ramp / VSRC_VPK_TARGET;
				float32_t vpk = (vsrc_rms_outer_active != 0U) ? vsrc_vpk_cmd : VSRC_VPK_TARGET;

				uref_a = ramp_scale * vpk * sin_a;
				uref_b = ramp_scale * vpk * sin_b;
				uref_c = ramp_scale * vpk * sin_c;
			}

			/* 供电是台式直流源，电压已知且稳，用常数归一化；
			   PE13/Udc 是治理装置侧母线通道，当前悬空不可用 */
			vhalf = 0.5f * VSRC_VDC_SUPPLY;

			kp = (DC_AC_State == 2) ? VSRC_KP    : 0.0f;   /* 同 CScript 的 enable 语义：仅闭环档启用 */
			rd = (DC_AC_State == 2) ? VSRC_RDAMP : 0.0f;

			ma = clampf((uref_a + kp*(uref_a - Uan) - rd*ISa) / vhalf, -VSRC_M_LIMIT, VSRC_M_LIMIT);
			mb = clampf((uref_b + kp*(uref_b - Ubn) - rd*ISb) / vhalf, -VSRC_M_LIMIT, VSRC_M_LIMIT);
			mc = clampf((uref_c + kp*(uref_c - Ucn) - rd*ISc) / vhalf, -VSRC_M_LIMIT, VSRC_M_LIMIT);

			/* 输出映射（接线必须与此一致，接好后单相注入验证相序！）：
			   A相→TimerA(底板PWM3座→全桥板H1)  B相→TimerB(PWM4座→H2)  C相→TimerE(PWM5座→H3)
			   调制比→CMP：CMP = 0.5·(m+1)·34000，34000 为 HRTIM 周期(20kHz) */
			HRTIM1->sTimerxRegs[HRTIM_TIMERINDEX_TIMER_A].CMP1xR = (uint32_t)(0.5f*(ma+1.0f)*34000.0f);
			HRTIM1->sTimerxRegs[HRTIM_TIMERINDEX_TIMER_B].CMP1xR = (uint32_t)(0.5f*(mb+1.0f)*34000.0f);
			HRTIM1->sTimerxRegs[HRTIM_TIMERINDEX_TIMER_E].CMP1xR = (uint32_t)(0.5f*(mc+1.0f)*34000.0f);
		}
		else
		{
			vpk_ramp = 0;   /* 停机或故障时清零，下次开机重新软启动 */
		}

		/* 每 50µs 只做平方累加；每 400 拍(=20ms=恰好一个工频周期)结算一次块 RMS
		   ——结构与 2024省赛A题 工程逐行一致（0.0025f = 1/400），换算系数已在
		   上面乘过，故结算处不再另乘增益 */
		sum_ua  += Uan*Uan;   sum_ub  += Ubn*Ubn;   sum_uc  += Ucn*Ucn;
		sum_isa += ISa*ISa;   sum_isb += ISb*ISb;   sum_isc += ISc*ISc;
		sum_udc += Udc;

		if (++rms_n >= 400)
		{
			Uan_rms = sqrtf(sum_ua  * 0.0025f);
			Ubn_rms = sqrtf(sum_ub  * 0.0025f);
			Ucn_rms = sqrtf(sum_uc  * 0.0025f);
			ISa_rms = sqrtf(sum_isa * 0.0025f);
			ISb_rms = sqrtf(sum_isb * 0.0025f);
			ISc_rms = sqrtf(sum_isc * 0.0025f);
			Udc_meas = sum_udc * 0.0025f;             /* 直流通道取块平均 */

			/* Average five RMS blocks, then adjust one common three-phase amplitude. */
			if ((DC_AC_State == 2U) &&
				(vpk_ramp >= (0.99f * VSRC_VPK_TARGET)) &&
				(g_power_fault == 0U))
			{
				vsrc_rms_avg_sum += (Uan_rms + Ubn_rms + Ucn_rms) * 0.333333f;

				if (++vsrc_rms_outer_div >= VSRC_RMS_PI_UPDATE_BLOCKS)
				{
					float32_t vsrc_rms_avg;

					vsrc_rms_outer_div = 0U;
					vsrc_rms_avg = vsrc_rms_avg_sum /
								   (float32_t)VSRC_RMS_PI_UPDATE_BLOCKS;
					vsrc_rms_avg_sum = 0.0f;

					vsrc_vpk_cmd = VSRC_VPK_TARGET +
							   pi_func(&vsrc_rms_pi, VSRC_VRMS_REF, vsrc_rms_avg);
					vsrc_rms_outer_active = 1U;
				}
			}
			else if ((vsrc_rms_outer_active != 0U) ||
					 (vsrc_rms_outer_div != 0U))
			{
				Vsrc_RmsOuter_Reset();
			}

			sum_ua=0;  sum_ub=0;  sum_uc=0;
			sum_isa=0; sum_isb=0; sum_isc=0; sum_udc=0;
			rms_n = 0;
		}

		I0 = (ISa + ISb + ISc) * 0.333333f;                           //零序电流
		I0_rms = cac_rms_I0(I0);
						
	
		/* 二级软件过流保护：每个控制周期进行瞬时电流检测，检测全部三相电流；
		一旦触发则锁存故障，并关闭所有桥臂输出。用于替代旧的 1 秒窗口 RMS 过流保护：
		旧逻辑通过 Ic_rms > 4 触发，存在约 1 秒滞后，且只停止 C/D/F 桥臂。 */
		{
			static uint16_t oc_cnt = 0;

			if (fabsf(ISa) > IPHASE_PEAK_LIMIT ||
				fabsf(ISb) > IPHASE_PEAK_LIMIT ||
				fabsf(ISc) > IPHASE_PEAK_LIMIT)
			{
				if (++oc_cnt >= OC_TRIP_DEBOUNCE)
				{
					/* 记录跳闸瞬间三相电流最大绝对值，供屏显定位跳闸原因 */
					g_trip_peak = fabsf(ISa);
					if (fabsf(ISb) > g_trip_peak) g_trip_peak = fabsf(ISb);
					if (fabsf(ISc) > g_trip_peak) g_trip_peak = fabsf(ISc);

					g_power_fault = 1;

					/* 关闭 TA1..TF2 全部输出，并通过 g_power_fault 锁存故障状态 */
					PowerStage_DisableAll();

					return;
				}
			}
			else
			{
				oc_cnt = 0;
			}
		}
	}

/* ADC1 is the longest HRTIM-triggered sequence in the active sample map.
   Its DMA TC event means all five ADC DMA buffers belong to this PWM cycle. */
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
	if ((hadc->Instance == ADC1) && (g_control_update_enabled != 0U))
	{
		Control_UpdateISR();
	}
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
