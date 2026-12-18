#include "main.h"
#include "inv.h"
#include "menu.h"

/***************************函数声明*****************************/
void System_Init(void);
void SystemClock_Config(void);

static void ADC_MissionUpdate(void);
static void Control_UpdateISR(void);
static void Meter_InitAll(void);
static void Meter_ReadForDisplay(void);
static inline float32_t clampf(float32_t x, float32_t min, float32_t max);
static void PowerStage_Trip(PowerFaultCode fault_code, float32_t fault_value);
static void PowerStage_TripDetailed(PowerFaultCode fault_code,
                                    PowerFaultDetailCode detail,
                                    float32_t fault_value,
                                    float32_t fault_limit,
                                    uint16_t confirm_count);
static void InverterProtection_Reset(void);
static uint8_t InverterProtection_Update(void);
static float32_t UdcMovingAverage_Update(float32_t sample);
static void UdcAdaptiveGains_Update(float32_t reference, float32_t feedback);
static void InverterRms_Update(float32_t uab, float32_t ubc, float32_t uca,
                               float32_t fout_hz);
/****************************宏定义区*******************************/

#define CONTROL_SAMPLE_FREQ_HZ       20000U    // ADC控制采样频率：20 kHz
#define METER_UPDATE_TIME_MS         500U      // 仪表数据每500 ms更新一次
#define METER_WINDOW_SAMPLES         \
    ((CONTROL_SAMPLE_FREQ_HZ * METER_UPDATE_TIME_MS) / 1000U)
#define METER_FILTER_ALPHA           1.0f      // 采样滤波系数
#define US_METER_DEADBAND_V          0.02f     // 各通道显示死区
#define IS_METER_DEADBAND_A          0.005f
#define UDC_METER_DEADBAND_V         0.02f
#define SW_OCP_TRIP_CURRENT_A        7.0f       // 软件逐拍过流阈值：电流峰值。
                                                //   4.98A/V × 2048LSB = ±8.22A 就是 ADC 满量程，
                                                //   原先写 10A 物理上永远达不到（等于没有过流保护）
#define SW_OCP_CONFIRM_SAMPLES       2U         // 连续两拍超限后锁存，约100us
#define IS_PEAK_LIMIT_A              4.5f       // 网侧电流参考矢量的峰值上限
#define ACDC_ADC_RAIL_LOW            16U        // ADC 原始码贴轨门限，与校准中点无关
#define ACDC_ADC_RAIL_HIGH           4079U
#define ACDC_START_LIMIT_A           2.0f       // 启动保持阶段的电流参考峰值上限
#define ACDC_START_LIMIT_MS          100U
#define ACDC_START_RAMP_MS           200U       // 保持结束后，限流值线性放宽至正常上限
#define ACDC_START_RAMP_SAMPLES      ((ACDC_START_RAMP_MS * CONTROL_SAMPLE_FREQ_HZ) / 1000U)
#define ACDC_START_UDC_RATIO         0.90f      // 启动联锁：母线≥网侧峰值×此值（预充完成）才允许使能
#define ACDC_START_MIN_GRID_V        5.0f       // 启动联锁：网侧电压低于此值视为无源，拒绝使能
#define PF_CMD_MIN                   0.20f      // PF指令下限：PF→0 时 tanφ→∞ 会产生 NaN
#define UDC_AVG_BLOCK_SAMPLES        200U       // 有功功率统计仍用10ms块平均
#define UDC_MOVING_AVG_SAMPLES       200U       // 母线外环用10ms滑动平均：100Hz陷波、约5ms群延迟
#define UDC_FF_LP_TAO                0.8f       // 调制归一化分母低通(≈700Hz)的tao：滤开关噪声、保留纹波
#define UDC_FF_MIN_V                 25.0f      // 归一化分母限幅（防除零/上电低压时过调制）
#define UDC_FF_MAX_V                 70.0f
#define PFC_DTCOMP_M                 0.003f     // 200ns死区下的单极性10kHz初值，仍需根据电流过零波形实测校准
#define PFC_DTCOMP_BAND_A            0.3f       // 死区补偿电流过零线性过渡带
#define PFC_QPR_KP                   15.0f      // 电流环基波准PR比例增益：电感振铃/啸叫时每次降3再试；跟踪偏慢则升
#define PFC_QPR_KR                   400.0f    // 基波谐振增益
#define PFC_QPR_WC                   10.0f      // 基波谐振带宽 rad/s
#define PFC_HC_KR                    300.0f     // 电流环 3/5/7 次谐波谐振增益（数值校验:PM≈38°）
#define PFC_HC_WC                    10.0f      // 谐波谐振带宽 rad/s
#define PFC_PHASE_TRIM_DEG           0.0f       // ★把台架校准的最终相位微调角填在这里(度，>0=电流向滞后方向移)。
                                                 //   注：PF被电源电压THD封顶(上限=1/√(1+THDu²)，THDu 6.5%→0.9979)，
                                                 //   trim只能消位移角，消不掉电压畸变那部分
/* 按母线器件和辅助电源额定范围填写留有瞬态余量的过压门限。
 * 0 表示门限待确认，KEY3 禁止启动整流。停机时保留原软件过压诊断。 */
#define UDC_BOARD_OVP_MV             65000U     // 板级母线软件过压门限，单位为毫伏
#define UDC_BOARD_OVP_V              ((float32_t)UDC_BOARD_OVP_MV / 1000.0f)
#define UDC_LEGACY_OVP_V             70.0f
#define UDC_OVP_TRIP_V               ((UDC_BOARD_OVP_V > 0.0f && UDC_BOARD_OVP_V < UDC_LEGACY_OVP_V) ? \
                                     UDC_BOARD_OVP_V : UDC_LEGACY_OVP_V)
#define UDC_TRACK_MAX_ERROR_V        3.0f       // 母线连续落后软启动基准时停机
#define UDC_TRACK_CONFIRM_MS         200U
#define UDC_TRACK_CONFIRM_SAMPLES    ((UDC_TRACK_CONFIRM_MS * CONTROL_SAMPLE_FREQ_HZ) / 1000U)
#define UDC_FAST_FOLDBACK_MARGIN_V    3.0f       // 快速卸载动作点最多高于母线目标3V
#define UDC_FAST_FOLDBACK_HEADROOM_V  4.0f       // 快速卸载动作点至少比硬OVP低4V
#define UDC_FAST_FOLDBACK_RELEASE_V   0.5f       // 回落到目标+0.5V后解除，避免阈值附近反复切换
#define UDC_REF_SLEW_V_PER_S         5.0f    /* 实验值（原 60.0f）：降低斜坡，把启动电流需求压到 0.02A 量级 */      // 电压基准软启动斜率：空载启动若直接给50V阶跃，
                                                //   积分冲入会过冲到60V+触发OVP(仿真验证60.4V@55ms)，
                                                //   带载时负载阻尼掩盖了该问题；斜坡后峰值仅51.2V
/* 电压外环增益（覆盖 pid_init 的默认值 kp=0.06/ki=15）。
 * ★kp=0.35 的来历(2026-07-28)：逆变器是"恒功率负载"(除以实测母线归一化，
 * 母线塌输出功率不变，呈负增量电阻约-100Ω)，旧 kp=0.06 阻尼比仅0.08，
 * 挂上逆变后母线以约6Hz极限环打摆——网侧电流包络被调幅，产生 50±22Hz
 * 间谐波边带(1.13A,不进THD统计桶)，PF 崩到 0.73、THD 在 1.2~20% 乱跳。
 * kp=0.35 阻尼比≈0.5，仿真验证 25W/50W 恒功率负载均稳定；
 * 100Hz 纹波由 10ms 块平均精确陷零，加大 kp 不会引入 3 次谐波。 */
#define UDC_LOOP_KP                  0.35f
#define UDC_LOOP_KI                  15.0f
#define UDC_ADAPT_KP_MAX             1.20f      // 0→2A负载阶跃时的最大比例增益
#define UDC_ADAPT_KI_MAX             18.0f      // 欠压阶段适度加快积分，稳态自动回到15
#define UDC_ADAPT_SAG_START_V        0.30f      // 小于0.3V不调度，避免噪声/量化抖动
#define UDC_ADAPT_SAG_FULL_V         2.20f      // 欠压达到2.2V时使用最大动态增益
#define UDC_ADAPT_ATTACK_ALPHA       0.20f      // 增益快速投入，约0.25ms时间常数
#define UDC_ADAPT_RELEASE_ALPHA      0.0025f     // 增益约20ms平滑退出，避免电流指令突降
#define UDC_BUS_CAPACITANCE_F        0.003080f  // 实物母线电容3080uF，供整定记录/诊断
#define UDC_TRANSIENT_MIN_V          55.0f      // 目标动态工作窗；不替代硬件保护
#define UDC_TRANSIENT_MAX_V          65.0f
#define INV_RMS_WINDOW_60HZ          333U       // 20kHz/60Hz=333.33，单周期实时RMS
#define INV_RMS_WINDOW_30HZ          667U       // 20kHz/30Hz=666.67
#define INV_RMS_WINDOW_MAX           INV_RMS_WINDOW_30HZ
#define UDC_TARGET_MIN_V             58.0f      // Udc目标下限（须高于电网峰值24√2≈34V）
#define UDC_TARGET_MAX_V             65.0f      // Udc目标上限（按母线电容/管子额定定）
/* ADC统一采用固定3.3V参考。以下为当前台架校准链折算后的最终增益，
 * 后续重新校准时只修改对应常数，不再继续追加乘除比例。 */
#define ADC_FIXED_VDDA_V             3.3f
#define ADC_FULL_SCALE_COUNTS        4095.0f
#define ADC_FIXED_LSB_V              (ADC_FIXED_VDDA_V / ADC_FULL_SCALE_COUNTS)
#define GRID_VOLTAGE_SENSE_GAIN      125.447067f/72.75f * 36.216f / 39.97f * 40.022f/32.3f * 43.263f
#define GRID_CURRENT_SENSE_GAIN      4.980800f
#define UDC_SENSE_BIAS_V             1.648f
#define UDC_VOLTAGE_SENSE_GAIN       48.449f 
#define INV_UAB_SENSE_GAIN           47.996f / 17.61f* 31.294f / 31.6f * 31.53f
#define INV_UBC_SENSE_GAIN           48.188f / 17.72f * 31.261f / 31.49f * 31.415f
/* 硬件逐拍过流(COMP4/PE7→FLT2)默认不启用：PE7 为飞线，悬空会误触发 FLT2 封死全部输出。
 * 飞线接好并确认 HW_OCP_TRIP_A 阈值后将本宏置 1。 */
#define ENABLE_HW_OCP                0

/* 三相逆变软件保护。当前硬件没有逆变相电流ADC，因此这里只处理能够由现有
 * Udc/Uab/Ubc/PWM状态可靠判定的异常；MOS直通仍必须依靠门极驱动器或HRTIM
 * 异步Fault硬件在亚微秒级关断，不能依赖20kHz软件保护。 */
#define INV_PROT_UDC_MIN_VLL_PU               0.85f   /* 母线仅能支撑85%目标线电压时才进入硬欠压区 */
#define INV_PROT_UDC_MARGIN_V                 0.5f
#define INV_PROT_UDC_CONFIRM_SAMPLES          400U    /* 20ms持续欠压，给10ms母线外环至少一次恢复机会 */
#define INV_PROT_LINE_PK_PER_RMS              1.77f   /* 约1.25×额定线电压峰值 */
#define INV_PROT_LINE_OVP_CONFIRM_SAMPLES     4U      /* 200us，抑制单点开关毛刺 */
#define INV_PROT_ADC_RAIL_LOW                 16U
#define INV_PROT_ADC_RAIL_HIGH                4079U
#define INV_PROT_ADC_RAIL_CONFIRM_SAMPLES     2U      /* 100us，检测反馈通道打满 */
#define INV_PROT_SAT_CONFIRM_SAMPLES          400U    /* 20ms持续饱和视为过载/反馈异常 */
#define INV_PROT_DUTY_TOL                     0.001f

typedef struct
{
    float32_t samples[UDC_MOVING_AVG_SAMPLES];
    float32_t sum;
    uint16_t index;
    uint16_t count;
} UdcMovingAverage;

typedef struct
{
    float32_t uab_sq[INV_RMS_WINDOW_MAX];
    float32_t ubc_sq[INV_RMS_WINDOW_MAX];
    float32_t uca_sq[INV_RMS_WINDOW_MAX];
    float32_t sum_uab_sq;
    float32_t sum_ubc_sq;
    float32_t sum_uca_sq;
    uint16_t index;
    uint16_t count;
    uint16_t window;
} InverterRealtimeRms;

/***************************变量定义区*****************************/
/* ADC DMA 缓冲由本文件唯一持有，adc.c 仅以 extern 引用。 */
uint32_t ADC1_Data[ADC1_BUFFER_SIZE] = {0U};
uint32_t ADC2_Data[ADC2_BUFFER_SIZE] = {0U};
uint32_t ADC3_Data[ADC3_BUFFER_SIZE] = {0U};
uint32_t ADC4_Data[ADC4_BUFFER_SIZE] = {0U};
uint32_t ADC5_Data[ADC5_BUFFER_SIZE] = {0U};
volatile uint32_t adc_frame_count = 0U;      /* 采样帧号：主循环看门狗的活性依据 */
volatile uint32_t adc_dma_error_mask = 0U;   /* DMA 故障位：ADC1-3 任一置位即封波 */

volatile uint16_t Mode = 0U;
uint16_t Key_val = 0U;

volatile uint16_t DC_AC_State = 0U;
volatile uint16_t AC_DC_State = 0U;
volatile uint8_t g_control_ready = 0U;
volatile uint8_t g_power_fault = 0U;
volatile PowerFaultCode g_power_fault_code = POWER_FAULT_NONE;
volatile float32_t g_power_fault_current = 0.0f;
volatile PowerFaultSnapshot g_power_fault_snapshot = {0};
volatile uint8_t g_fault_detail_page = 0U;
volatile uint8_t g_pfc_mod_saturated = 0U;      /* 整流调制饱和实时标志，供在线调试观察 */
volatile uint16_t g_pfc_mod_sat_count = 0U;     /* 连续饱和拍数，最大保持65535 */
volatile uint8_t g_inv_ov_line_id = 0U;         /* 逆变线过压相别：1=AB，2=BC，3=CA */
volatile float32_t g_inv_ov_uab = 0.0f;         /* 以下变量在INV-OV封波前锁存 */
volatile float32_t g_inv_ov_ubc = 0.0f;
volatile float32_t g_inv_ov_uca = 0.0f;
volatile float32_t g_inv_ov_udc = 0.0f;
volatile float32_t g_inv_ov_limit = 0.0f;
volatile uint16_t g_inv_ov_adc4_raw = 0U;
volatile uint16_t g_inv_ov_adc5_raw = 0U;
static uint8_t g_sw_ocp_count = 0U;
static uint16_t g_acdc_start_ticks = 0U;        /* 启动限流的保持及斜坡倒计时 */
static uint16_t g_udc_track_count = 0U;
static float32_t g_acdc_pwm_m = 0.0f;           /* 上一拍写入 PWM 的有符号调制量 */
static uint16_t g_inv_uv_count = 0U;
static uint16_t g_inv_sat_count = 0U;
static uint8_t g_inv_sat_reason_accum = INV_SAT_REASON_NONE;
static uint8_t g_inv_line_ov_count = 0U;
static uint8_t g_inv_adc_rail_count = 0U;

float32_t Us  = 0, Us_meter  = 0.0f;
float32_t Is  = 0, Is_meter  = 0.0f, Is_target = 0, Is_Ctrl = 0;
float32_t Udc = 0, Udc_meter = 0.0f;
volatile float32_t Udc_target = 60.0f;          /* 主循环写/ISR读 */

static MeterChannel g_meter_us;
static MeterChannel g_meter_is;
static MeterChannel g_meter_udc;

float32_t PF = 1.0f, tan_phi = 0.0f, ip_cmd = 0, iq_cmd = 0, iq_limit = 0;
volatile float32_t PF_cmd = 1.0f;               /* 主循环写/ISR读 */
float32_t PF_meas = 0.0f;                       /* 实测功率因数 = P/S（LCD显示，与功分仪对照） */
static hBlockAvg g_p_avg = BLKAVG(UDC_AVG_BLOCK_SAMPLES);   /* 库(Simple_LP)：有功功率10ms块平均 */
static float32_t g_trim_cos = 1.0f, g_trim_sin = 0.0f;      /* 相位微调的cos/sin，init时算一次 */
float32_t q_direction = 1;    // 电压电流超前/滞后关系

SOGI_PLL_DATA_DEF SOGI_US;    // 锁相环结构体
QPRController QPR_IS;         // QPR控制器结构体
QPRController QPR_IS3;        // 电流环3次谐波谐振补偿
QPRController QPR_IS5;        // 电流环5次谐波谐振补偿
QPRController QPR_IS7;        // 电流环7次谐波谐振补偿
PID_CONTROLLER PID_UDC;       // PID控制器结构体

float32_t Udc_ctrl = 0.0f;    // 10ms滑动平均后的母线电压（100Hz陷波，约5ms群延迟）
static float32_t udc_ref_soft = 0.0f;   // 软启动后的电压基准：停机时跟踪实测母线，运行时斜坡逼近Udc_target
float32_t Udc_ff = 60.0f;     // 低通后的母线电压（调制归一化分母，调试观测用）
static UdcMovingAverage g_udc_avg = {{0.0f}, 0.0f, 0U, 0U};
static hLP_Filter g_udc_ff_lp = {60.0f, UDC_FF_LP_TAO};       // 库(Simple_LP)：一阶低通，初值50V
volatile uint8_t g_udc_fast_foldback = 0U;  // 甩负载快速卸载状态，供在线调试观察
volatile float32_t g_udc_adapt_factor = 0.0f;
volatile float32_t g_udc_kp_active = UDC_LOOP_KP;
volatile float32_t g_udc_ki_active = UDC_LOOP_KI;

InvController INV;            // 三相三线PR逆变控制器
float32_t Uab_inv = 0.0f, Ubc_inv = 0.0f, Uca_inv = 0.0f;
volatile float32_t g_inv_uab_mean_sq = 0.0f;
volatile float32_t g_inv_ubc_mean_sq = 0.0f;
volatile float32_t g_inv_uca_mean_sq = 0.0f;
volatile uint8_t g_inv_rms_valid = 0U;
volatile float32_t Vll_target = INV_VLL_DEFAULT_RMS;
static InverterRealtimeRms g_inv_rms = {{0.0f}, {0.0f}, {0.0f},
                                       0.0f, 0.0f, 0.0f,
                                       0U, 0U, 0U};

/*************************功率级安全控制*************************/
static inline void PowerStage_DisableAll(void)
{
    HRTIM1->sCommonRegs.ODISR = 0x00000FFFU;
}

static void PowerFault_Capture(PowerFaultDetailCode detail,
                               float32_t fault_value,
                               float32_t fault_limit,
                               uint16_t confirm_count)
{
    /* valid最后发布；主循环只有在g_power_fault置位后才读取，不会看到半帧快照。 */
    g_power_fault_snapshot.valid = 0U;
    g_power_fault_snapshot.detail = (uint8_t)detail;
    g_power_fault_snapshot.acdc_on = (uint8_t)(AC_DC_State != 0U);
    g_power_fault_snapshot.inv_on = (uint8_t)(DC_AC_State != 0U);
    g_power_fault_snapshot.inv_closed_loop = INV.closed_loop_en;
    g_power_fault_snapshot.inv_fb_ok = INV.fb_ok;
    g_power_fault_snapshot.inv_fb_fault = INV.fb_fault;
    g_power_fault_snapshot.inv_dpwm_active = INV.dpwm_active;
    g_power_fault_snapshot.confirm_count = confirm_count;
    g_power_fault_snapshot.pfc_sat_count = g_pfc_mod_sat_count;
    g_power_fault_snapshot.tick_ms = HAL_GetTick();
    g_power_fault_snapshot.adc_frame = adc_frame_count;

    g_power_fault_snapshot.fault_value = fault_value;
    g_power_fault_snapshot.fault_limit = fault_limit;
    g_power_fault_snapshot.udc = Udc;
    g_power_fault_snapshot.udc_ctrl = Udc_ctrl;
    g_power_fault_snapshot.udc_ff = Udc_ff;
    g_power_fault_snapshot.udc_target = Udc_target;
    g_power_fault_snapshot.us = Us;
    g_power_fault_snapshot.is = Is;
    g_power_fault_snapshot.is_target = Is_target;
    g_power_fault_snapshot.acdc_pwm_m = g_acdc_pwm_m;
    g_power_fault_snapshot.udc_ref_soft = udc_ref_soft;
    g_power_fault_snapshot.ip_cmd = ip_cmd;
    g_power_fault_snapshot.pf = PF;
    g_power_fault_snapshot.adapt_factor = g_udc_adapt_factor;
    g_power_fault_snapshot.udc_kp = g_udc_kp_active;
    g_power_fault_snapshot.udc_ki = g_udc_ki_active;
    g_power_fault_snapshot.uab = Uab_inv;
    g_power_fault_snapshot.ubc = Ubc_inv;
    g_power_fault_snapshot.uca = Uca_inv;
    g_power_fault_snapshot.fout_hz = INV.fout_hz;
    g_power_fault_snapshot.fb_mag = INV.fb_mag_lp.out;
    g_power_fault_snapshot.ref_mag = INV.ref_mag_lp.out;
    g_power_fault_snapshot.dot_a = INV.dot_a_lp.out;
    g_power_fault_snapshot.dot_b = INV.dot_b_lp.out;
    g_power_fault_snapshot.corr_a = INV.valpha_corr;
    g_power_fault_snapshot.corr_b = INV.vbeta_corr;
    g_power_fault_snapshot.corr_raw_a = INV.valpha_corr_raw;
    g_power_fault_snapshot.corr_raw_b = INV.vbeta_corr_raw;
    g_power_fault_snapshot.qpr_corr_limit = INV.qpr_corr_limit;
    g_power_fault_snapshot.cmd_mag = INV.cmd_mag_before_limit;
    g_power_fault_snapshot.cmd_limit = INV.cmd_mag_limit;
    g_power_fault_snapshot.pwm_a = INV.pwm.ta;
    g_power_fault_snapshot.pwm_b = INV.pwm.tb;
    g_power_fault_snapshot.pwm_c = INV.pwm.tc;
    g_power_fault_snapshot.adc1_raw = (uint16_t)(ADC1_Data[ADC1_INDEX] & 0x0FFFU);
    g_power_fault_snapshot.adc2_raw = (uint16_t)(ADC2_Data[ADC2_INDEX] & 0x0FFFU);
    g_power_fault_snapshot.adc2_offset = adc_offset_adc2;
    g_power_fault_snapshot.adc3_raw = (uint16_t)(ADC3_Data[ADC3_INDEX] & 0x0FFFU);
    g_power_fault_snapshot.adc4_raw = (uint16_t)(ADC4_Data[ADC4_INDEX] & 0x0FFFU);
    g_power_fault_snapshot.adc5_raw = (uint16_t)(ADC5_Data[ADC5_INDEX] & 0x0FFFU);
    __DMB();
    g_power_fault_snapshot.valid = 1U;
}

static void PowerStage_TripDetailed(PowerFaultCode fault_code,
                                    PowerFaultDetailCode detail,
                                    float32_t fault_value,
                                    float32_t fault_limit,
                                    uint16_t confirm_count)
{
    /* 保留第一次触发原因，避免随后出现的派生故障覆盖根因。 */
    if (g_power_fault != 0U)
    {
        PowerStage_DisableAll();
        return;
    }

    /* 第一条动作就是封锁引脚；随后锁存的软件快照不会延迟功率器件关断。 */
    PowerStage_DisableAll();
    PowerFault_Capture(detail, fault_value, fault_limit, confirm_count);
    g_power_fault_code = fault_code;
    g_power_fault_current = fault_value;   /* 兼容旧调试变量 */
    g_fault_detail_page = 0U;
    g_power_fault = 1U;

    AC_DC_State = 0U;
    DC_AC_State = 0U;
    Is_Ctrl = 0.0f;
    g_udc_fast_foldback = 0U;
    g_pfc_mod_saturated = 0U;
    g_pfc_mod_sat_count = 0U;

    g_udc_track_count = 0U;
    g_acdc_pwm_m = 0.0f;
    /* 输出已被ODISR封锁；以下写入只为下次受控启动准备中点比较值。 */
    ACDC_PWM_Out(0.0f);
    svpwm_output_duty(0.5f, 0.5f, 0.5f, &INV.pwm, SVPWM_BRIDGE_INV3PH);
    INV_Reset(&INV);
    InverterProtection_Reset();
}

static void PowerStage_Trip(PowerFaultCode fault_code, float32_t fault_value)
{
    float32_t fault_limit = 0.0f;
    uint16_t confirm_count = 1U;

    switch (fault_code)
    {
        case POWER_FAULT_SW_OCP:
            fault_limit = SW_OCP_TRIP_CURRENT_A;
            confirm_count = SW_OCP_CONFIRM_SAMPLES;
            break;
        case POWER_FAULT_UDC_OVP:
            fault_limit = UDC_OVP_TRIP_V;
            break;
        case POWER_FAULT_ADC_WATCHDOG:
            fault_limit = 10.0f;
            break;
        case POWER_FAULT_HW_OCP:
            fault_limit = HW_OCP_TRIP_A;
            break;
        default:
            break;
    }
    PowerStage_TripDetailed(fault_code, POWER_DETAIL_NONE,
                            fault_value, fault_limit, confirm_count);
}

static inline float32_t UdcFoldbackTrip(float32_t target)
{
    return fminf(target + UDC_FAST_FOLDBACK_MARGIN_V,
                 UDC_OVP_TRIP_V - UDC_FAST_FOLDBACK_HEADROOM_V);
}

/*
 * KEY3 使能前的联锁检查（只在主循环按键处理里调用）：
 *   返回 0 = 允许使能，同时装载启动电流软限幅倒计时；
 *   返回 1 = 拒绝，拒绝原因已经写到 LCD 整流页第8行。
 * 为什么需要：母线没预充时 m=Us/Udc 一上来就贴 ±0.95 限幅，桥压追不上网压，
 * 2mH 电感上留下 (Us-0.95·Udc) 的净压差，电流按每毫秒几安往上冲。
 */
static uint8_t ACDC_StartInterlock(void)
{
#if (UDC_BOARD_OVP_MV == 0U)
    Menu_Noticef(3000U, "请设置母线保护");
    return 1U;
#else
    float32_t us_peak;
    float32_t udc_need;
    float32_t target = Udc_target;

    /* 检查限幅后的卸载动作点，确保它仍高于解除点。 */
    if (!(UdcFoldbackTrip(target) > target + UDC_FAST_FOLDBACK_RELEASE_V))
    {
        Menu_Noticef(3000U, "母线目标不合规");
        return 1U;
    }
    if ((adc_offset_fail_mask & 0x03U) != 0U)
    {
        Menu_Noticef(3000U, "采样零点异常");
        return 1U;
    }
    if (Us_meter < ACDC_START_MIN_GRID_V)
    {
        Menu_Noticef(3000U, "无交流输入 %.1fV", Us_meter);
        return 1U;
    }

    us_peak  = Us_meter * 1.41421356f;
    udc_need = us_peak * ACDC_START_UDC_RATIO;
    if (Udc_ctrl < udc_need)
    {
        Menu_Noticef(3000U, "预充不足 %.1f<%.1fV", Udc_ctrl, udc_need);
        return 1U;
    }

    g_acdc_start_ticks = (uint16_t)(((ACDC_START_LIMIT_MS * CONTROL_SAMPLE_FREQ_HZ) / 1000U) +
                                    ACDC_START_RAMP_SAMPLES);
    return 0U;
#endif
}

static void InverterProtection_Reset(void)
{
    g_inv_uv_count = 0U;
    g_inv_sat_count = 0U;
    g_inv_sat_reason_accum = INV_SAT_REASON_NONE;
    g_inv_line_ov_count = 0U;
    g_inv_adc_rail_count = 0U;
}

/*
 * 每个20kHz控制周期在INV_ControlISR之后调用。
 * 返回1表示已锁存故障并立即封锁全部HRTIM输出，调用者必须结束本拍控制。
 */
static uint8_t InverterProtection_Update(void)
{
    float32_t udc_min;
    float32_t line_pk_limit;
    float32_t line_abs_max;
    float32_t uab_abs;
    float32_t ubc_abs;
    float32_t uca_abs;
    float32_t bad_duty = -1.0f;
    uint32_t adc4_raw;
    uint32_t adc5_raw;
    uint8_t line_id;
    uint8_t duty_valid;
    uint8_t pwm_nan;
    uint8_t dpwm_zero_count = 0U;

    if (DC_AC_State == 0U)
    {
        InverterProtection_Reset();
        return 0U;
    }

    /*
     * INV_ControlISR已按实测Udc自动压低电压基准，短时母线下跌不会进入深度过调制。
     * 仅当母线连续20ms无法支撑85%目标线电压时才锁存，避免负载接入瞬间误跳闸。
     */
    udc_min = Vll_target * 1.4736f * INV_PROT_UDC_MIN_VLL_PU +
              INV_PROT_UDC_MARGIN_V;
    if (Udc < udc_min)
    {
        if (g_inv_uv_count < INV_PROT_UDC_CONFIRM_SAMPLES) {g_inv_uv_count++;}
        if (g_inv_uv_count >= INV_PROT_UDC_CONFIRM_SAMPLES)
        {
            PowerStage_TripDetailed(POWER_FAULT_INV_UDC_UV,
                                    POWER_DETAIL_NONE,
                                    Udc, udc_min, g_inv_uv_count);
            return 1U;
        }
    }
    else
    {
        g_inv_uv_count = 0U;
    }

    /* 反馈ADC打满通常意味着采样链路过压、断线后被拉到电源轨或增益严重错误。 */
    adc4_raw = ADC4_Data[ADC4_INDEX] & 0x0FFFU;
    adc5_raw = ADC5_Data[ADC5_INDEX] & 0x0FFFU;
    if ((adc4_raw <= INV_PROT_ADC_RAIL_LOW) || (adc4_raw >= INV_PROT_ADC_RAIL_HIGH) ||
        (adc5_raw <= INV_PROT_ADC_RAIL_LOW) || (adc5_raw >= INV_PROT_ADC_RAIL_HIGH))
    {
        if (g_inv_adc_rail_count < INV_PROT_ADC_RAIL_CONFIRM_SAMPLES) {g_inv_adc_rail_count++;}
        if (g_inv_adc_rail_count >= INV_PROT_ADC_RAIL_CONFIRM_SAMPLES)
        {
            uint8_t adc4_bad = ((adc4_raw <= INV_PROT_ADC_RAIL_LOW) ||
                                (adc4_raw >= INV_PROT_ADC_RAIL_HIGH)) ? 1U : 0U;
            PowerStage_TripDetailed(POWER_FAULT_INV_FB,
                                    (adc4_bad != 0U) ? POWER_DETAIL_ADC4_RAIL :
                                                      POWER_DETAIL_ADC5_RAIL,
                                    (float32_t)((adc4_bad != 0U) ? adc4_raw : adc5_raw),
                                    (float32_t)INV_PROT_ADC_RAIL_HIGH,
                                    g_inv_adc_rail_count);
            return 1U;
        }
    }
    else
    {
        g_inv_adc_rail_count = 0U;
    }

    /* 输出线电压瞬时峰值同时受目标幅值和母线物理上限约束。 */
    uab_abs = fabsf(Uab_inv);
    ubc_abs = fabsf(Ubc_inv);
    uca_abs = fabsf(Uca_inv);
    line_abs_max = uab_abs;
    line_id = 1U;
    if (ubc_abs > line_abs_max)
    {
        line_abs_max = ubc_abs;
        line_id = 2U;
    }
    if (uca_abs > line_abs_max)
    {
        line_abs_max = uca_abs;
        line_id = 3U;
    }
    line_pk_limit = INV_PROT_LINE_PK_PER_RMS * Vll_target;
    if (line_abs_max > line_pk_limit)
    {
        if (g_inv_line_ov_count < INV_PROT_LINE_OVP_CONFIRM_SAMPLES) {g_inv_line_ov_count++;}
        if (g_inv_line_ov_count >= INV_PROT_LINE_OVP_CONFIRM_SAMPLES)
        {
            /*
             * 先封锁功率输出，再保存最终确认拍的完整快照。PowerStage_Trip()会再次
             * 执行封锁并锁存故障码；这里提前封锁，避免快照写入增加关断延迟。
             */
            PowerStage_DisableAll();
            g_inv_ov_line_id = line_id;
            g_inv_ov_uab = Uab_inv;
            g_inv_ov_ubc = Ubc_inv;
            g_inv_ov_uca = Uca_inv;
            g_inv_ov_udc = Udc;
            g_inv_ov_limit = line_pk_limit;
            g_inv_ov_adc4_raw = (uint16_t)adc4_raw;
            g_inv_ov_adc5_raw = (uint16_t)adc5_raw;
            PowerStage_TripDetailed(POWER_FAULT_INV_LINE_OV,
                                    (line_id == 1U) ? POWER_DETAIL_INV_OV_AB :
                                    ((line_id == 2U) ? POWER_DETAIL_INV_OV_BC :
                                                       POWER_DETAIL_INV_OV_CA),
                                    line_abs_max, line_pk_limit,
                                    g_inv_line_ov_count);
            return 1U;
        }
    }
    else
    {
        g_inv_line_ov_count = 0U;
    }

    /*
     * NaN或越界占空比不得写入功率桥。
     * 连续SVPWM：三相均须在0.02~0.98。
     * DPWMMIN：必须恰好一相为0（低侧钳位），另外两相仍须在0.02~0.98。
     * 不能简单把三相下限全部放宽到0，否则算法异常造成的多桥臂钳位会漏检。
     */
    if (INV.dpwm_active != 0U)
    {
        if (INV.pwm.ta <= INV_PROT_DUTY_TOL) {dpwm_zero_count++;}
        if (INV.pwm.tb <= INV_PROT_DUTY_TOL) {dpwm_zero_count++;}
        if (INV.pwm.tc <= INV_PROT_DUTY_TOL) {dpwm_zero_count++;}

        duty_valid = ((INV.pwm.ta == INV.pwm.ta) &&
                      (INV.pwm.tb == INV.pwm.tb) &&
                      (INV.pwm.tc == INV.pwm.tc) &&
                      (INV.pwm.ta >= -INV_PROT_DUTY_TOL) &&
                      (INV.pwm.tb >= -INV_PROT_DUTY_TOL) &&
                      (INV.pwm.tc >= -INV_PROT_DUTY_TOL) &&
                      (INV.pwm.ta <= (SVPWM_DUTY_MAX + INV_PROT_DUTY_TOL)) &&
                      (INV.pwm.tb <= (SVPWM_DUTY_MAX + INV_PROT_DUTY_TOL)) &&
                      (INV.pwm.tc <= (SVPWM_DUTY_MAX + INV_PROT_DUTY_TOL)) &&
                      ((INV.pwm.ta <= INV_PROT_DUTY_TOL) ||
                       (INV.pwm.ta >= (SVPWM_DUTY_MIN - INV_PROT_DUTY_TOL))) &&
                      ((INV.pwm.tb <= INV_PROT_DUTY_TOL) ||
                       (INV.pwm.tb >= (SVPWM_DUTY_MIN - INV_PROT_DUTY_TOL))) &&
                      ((INV.pwm.tc <= INV_PROT_DUTY_TOL) ||
                       (INV.pwm.tc >= (SVPWM_DUTY_MIN - INV_PROT_DUTY_TOL))) &&
                      (dpwm_zero_count == 1U)) ? 1U : 0U;
    }
    else
    {
        duty_valid = ((INV.pwm.ta == INV.pwm.ta) &&
                      (INV.pwm.tb == INV.pwm.tb) &&
                      (INV.pwm.tc == INV.pwm.tc) &&
                      (INV.pwm.ta >= (SVPWM_DUTY_MIN - INV_PROT_DUTY_TOL)) &&
                      (INV.pwm.ta <= (SVPWM_DUTY_MAX + INV_PROT_DUTY_TOL)) &&
                      (INV.pwm.tb >= (SVPWM_DUTY_MIN - INV_PROT_DUTY_TOL)) &&
                      (INV.pwm.tb <= (SVPWM_DUTY_MAX + INV_PROT_DUTY_TOL)) &&
                      (INV.pwm.tc >= (SVPWM_DUTY_MIN - INV_PROT_DUTY_TOL)) &&
                      (INV.pwm.tc <= (SVPWM_DUTY_MAX + INV_PROT_DUTY_TOL))) ? 1U : 0U;
    }
    pwm_nan = ((INV.pwm.ta != INV.pwm.ta) ||
               (INV.pwm.tb != INV.pwm.tb) ||
               (INV.pwm.tc != INV.pwm.tc)) ? 1U : 0U;
    if (duty_valid == 0U)
    {
        if ((INV.pwm.ta == INV.pwm.ta) &&
            ((INV.pwm.ta < -INV_PROT_DUTY_TOL) ||
             (INV.pwm.ta > (SVPWM_DUTY_MAX + INV_PROT_DUTY_TOL)))) {bad_duty = INV.pwm.ta;}
        else if ((INV.pwm.tb == INV.pwm.tb) &&
                 ((INV.pwm.tb < -INV_PROT_DUTY_TOL) ||
                  (INV.pwm.tb > (SVPWM_DUTY_MAX + INV_PROT_DUTY_TOL)))) {bad_duty = INV.pwm.tb;}
        else if ((INV.pwm.tc == INV.pwm.tc) &&
                 ((INV.pwm.tc < -INV_PROT_DUTY_TOL) ||
                  (INV.pwm.tc > (SVPWM_DUTY_MAX + INV_PROT_DUTY_TOL)))) {bad_duty = INV.pwm.tc;}
        else if (INV.dpwm_active != 0U)
        {
            if ((INV.pwm.ta > INV_PROT_DUTY_TOL) &&
                (INV.pwm.ta < (SVPWM_DUTY_MIN - INV_PROT_DUTY_TOL))) {bad_duty = INV.pwm.ta;}
            else if ((INV.pwm.tb > INV_PROT_DUTY_TOL) &&
                     (INV.pwm.tb < (SVPWM_DUTY_MIN - INV_PROT_DUTY_TOL))) {bad_duty = INV.pwm.tb;}
            else if ((INV.pwm.tc > INV_PROT_DUTY_TOL) &&
                     (INV.pwm.tc < (SVPWM_DUTY_MIN - INV_PROT_DUTY_TOL))) {bad_duty = INV.pwm.tc;}
            else {bad_duty = (float32_t)dpwm_zero_count;}
        }
        else
        {
            if ((INV.pwm.ta == INV.pwm.ta) &&
                (INV.pwm.ta < (SVPWM_DUTY_MIN - INV_PROT_DUTY_TOL))) {bad_duty = INV.pwm.ta;}
            else if ((INV.pwm.tb == INV.pwm.tb) &&
                     (INV.pwm.tb < (SVPWM_DUTY_MIN - INV_PROT_DUTY_TOL))) {bad_duty = INV.pwm.tb;}
            else if ((INV.pwm.tc == INV.pwm.tc) &&
                     (INV.pwm.tc < (SVPWM_DUTY_MIN - INV_PROT_DUTY_TOL))) {bad_duty = INV.pwm.tc;}
        }
        PowerStage_TripDetailed(POWER_FAULT_INV_PWM,
                                (pwm_nan != 0U) ? POWER_DETAIL_INV_PWM_NAN :
                                ((bad_duty == -1.0f) ? POWER_DETAIL_INV_PWM_PATTERN :
                                                      POWER_DETAIL_INV_PWM_RANGE),
                                bad_duty, SVPWM_DUTY_MAX, 1U);
        return 1U;
    }

    if ((INV.closed_loop_en != 0U) && (INV.ramp > 0.8f))
    {
        /* 现有INV反馈自检发现幅值丢失/相序错误时，不再静默退回开环，而是封波。 */
        if (INV.fb_fault != 0U)
        {
            PowerFaultDetailCode fb_detail = POWER_DETAIL_INV_FB_MULTIPLE;
            if (INV.fb_fault_reason == INV_FB_FAULT_MAG_LOSS)
            {
                fb_detail = POWER_DETAIL_INV_FB_MAG_LOSS;
            }
            else if (INV.fb_fault_reason == INV_FB_FAULT_POLARITY)
            {
                fb_detail = POWER_DETAIL_INV_FB_POLARITY;
            }
            else if (INV.fb_fault_reason == INV_FB_FAULT_NOT_ARMED)
            {
                fb_detail = POWER_DETAIL_INV_FB_NOT_ARMED;
            }
            PowerStage_TripDetailed(POWER_FAULT_INV_FB, fb_detail,
                                    (float32_t)INV.fb_fault_reason, 0.0f, 1U);
            return 1U;
        }

        /* 长时间处于QPR/矢量限幅通常表示负载过重、母线不足或反馈极性错误。 */
        if (INV.cmd_saturated != 0U)
        {
            g_inv_sat_reason_accum |= INV.cmd_sat_reason;
            if (g_inv_sat_count < INV_PROT_SAT_CONFIRM_SAMPLES) {g_inv_sat_count++;}
            if (g_inv_sat_count >= INV_PROT_SAT_CONFIRM_SAMPLES)
            {
                PowerFaultDetailCode sat_detail = POWER_DETAIL_INV_SAT_BOTH;
                if (g_inv_sat_reason_accum == INV_SAT_REASON_QPR_LIMIT)
                {
                    sat_detail = POWER_DETAIL_INV_SAT_QPR;
                }
                else if (g_inv_sat_reason_accum == INV_SAT_REASON_VECTOR_LIMIT)
                {
                    sat_detail = POWER_DETAIL_INV_SAT_VECTOR;
                }
                PowerStage_TripDetailed(POWER_FAULT_INV_SAT, sat_detail,
                                        fmaxf(fabsf(INV.valpha_corr), fabsf(INV.vbeta_corr)),
                                        (sat_detail == POWER_DETAIL_INV_SAT_QPR) ?
                                        INV.qpr_corr_limit : INV.cmd_mag_limit,
                                        g_inv_sat_count);
                return 1U;
            }
        }
        else
        {
            g_inv_sat_count = 0U;
            g_inv_sat_reason_accum = INV_SAT_REASON_NONE;
        }
    }
    else
    {
        g_inv_sat_count = 0U;
        g_inv_sat_reason_accum = INV_SAT_REASON_NONE;
    }

    return 0U;
}

/***************************主函数区*****************************/
int main(void)
{
    System_Init();
	
	/* 基波准PR：wc 由 5→10 rad/s，提升对电网频率漂移的鲁棒性；
	 * 3/5/7 次谐波谐振器 Kp=0（比例增益只保留在基波控制器上）。 */
	QPR_Init(&QPR_IS,  PFC_QPR_KP, PFC_QPR_KR, value_2pi * 50.0f, PFC_QPR_WC, 0.00005f);
	QPR_Init(&QPR_IS3, 0.0f,  PFC_HC_KR, value_2pi * 150.0f, PFC_HC_WC, 0.00005f);
	QPR_Init(&QPR_IS5, 0.0f,  PFC_HC_KR, value_2pi * 250.0f, PFC_HC_WC, 0.00005f);
	QPR_Init(&QPR_IS7, 0.0f,  PFC_HC_KR, value_2pi * 350.0f, PFC_HC_WC, 0.00005f);
	pid_init(&PID_UDC);
	pid_set_gains(&PID_UDC, UDC_LOOP_KP, UDC_LOOP_KI);   /* 恒功率负载(逆变)下的阻尼整定，见宏注释 */
	sogi_pll_init(&SOGI_US, 50.0f, 0.00005f);
	INV_Init(&INV);

	/* 相位微调只在初始化算一次三角函数，ISR 内仅一次旋转乘加 */
	g_trim_cos = cosf(PFC_PHASE_TRIM_DEG * 0.0174533f);
	g_trim_sin = sinf(PFC_PHASE_TRIM_DEG * 0.0174533f);
    g_control_ready = 1U;

    uint32_t frame_snapshot = 0U;
    uint32_t wd_last_ms = 0U;
    while (1)
    {
        /* ISR 活性看门狗：功率级使能时采样帧号必须持续前进。
         * ★必须按【时间】而非按【循环圈数】检查——2026-07-28 教训：菜单引擎
         * 把主循环提速到微秒级后，"每圈比一次帧号"快过 50µs 采样周期，
         * 帧号来不及前进就被误判中断死亡，一启动整流立刻误跳闸。
         * 现改为每 ≥10ms 核对一次：中断存活期间必前进约 200 帧，判据可靠。 */
        uint32_t wd_now = HAL_GetTick();
        if ((wd_now - wd_last_ms) >= 10U)
        {
            if (((AC_DC_State == 1U) || (DC_AC_State == 1U)) && (g_power_fault == 0U)
                && (adc_frame_count == frame_snapshot))
            {
                PowerStage_Trip(POWER_FAULT_ADC_WATCHDOG, (float32_t)(wd_now - wd_last_ms));
            }
            frame_snapshot = adc_frame_count;
            wd_last_ms = wd_now;
        }

        Key_val = KEY_Scan(0);

        if (Key_val == KEY2_PRES)
        {
            if (g_power_fault != 0U)
            {
                g_fault_detail_page ^= 1U;   /* 故障锁存时KEY2只切换诊断详情页 */
            }
            else
            {
                Mode++;
                Mode %= MENU_PAGE_COUNT;   /* 0=整流，1=逆变 */
            }
        }

        /* 故障页覆盖普通页面：KEY5在任意原页面都能停机并清除可恢复故障。 */
        if (g_power_fault != 0U)
        {
            if (Key_val == KEY5_PRES)
            {
                AC_DC_State = 0U;
                DC_AC_State = 0U;
                Is_Ctrl = 0.0f;
                HAL_HRTIM_WaveformOutputStop(&hhrtim1, HRTIM_OUTPUT_TE1 | HRTIM_OUTPUT_TE2);
                HAL_HRTIM_WaveformOutputStop(&hhrtim1, HRTIM_OUTPUT_TA1 | HRTIM_OUTPUT_TA2);
                HAL_HRTIM_WaveformOutputStop(&hhrtim1, INV_OUTPUTS_ALL);
                INV_Reset(&INV);

                if ((g_power_fault_code != POWER_FAULT_ADC_DMA) &&
                    (g_power_fault_code != POWER_FAULT_ADC_WATCHDOG) &&
                    (g_power_fault_code != POWER_FAULT_HW_OCP))
                {
                    uint32_t primask = __get_PRIMASK();
                    __disable_irq();
                    g_power_fault_code = POWER_FAULT_NONE;
                    g_power_fault_current = 0.0f;
                    g_sw_ocp_count = 0U;
                    g_power_fault_snapshot.valid = 0U;
                    g_fault_detail_page = 0U;
                    g_power_fault = 0U;
                    if (primask == 0U) {__enable_irq();}
                }
            }
            Menu_Poll(Mode);
            continue;
        }

        switch (Mode)
        {
            case 0:
				if(Key_val == KEY5_PRES)
				{
					/* Mode0 KEY5 = 全局停机：整流与逆变一起关断。
					 * 软件过流/母线过压允许停机后人工清锁存；ADC DMA或帧看门狗
					 * 表示采样链路已经失效，未完整重启ADC前禁止再次使能，必须复位。 */
					AC_DC_State = 0;
					DC_AC_State = 0;
                    Is_Ctrl = 0.0f;
					HAL_HRTIM_WaveformOutputStop(&hhrtim1, HRTIM_OUTPUT_TE1|HRTIM_OUTPUT_TE2);
					HAL_HRTIM_WaveformOutputStop(&hhrtim1, HRTIM_OUTPUT_TA1|HRTIM_OUTPUT_TA2);
					HAL_HRTIM_WaveformOutputStop(&hhrtim1, INV_OUTPUTS_ALL);
					INV_Reset(&INV);
					if ((g_power_fault_code != POWER_FAULT_ADC_DMA) &&
					    (g_power_fault_code != POWER_FAULT_ADC_WATCHDOG) &&
					    (g_power_fault_code != POWER_FAULT_HW_OCP))
					{
						uint32_t primask = __get_PRIMASK();
						__disable_irq();
						g_power_fault_code = POWER_FAULT_NONE;
						g_power_fault_current = 0.0f;
						g_sw_ocp_count = 0U;
						g_power_fault_snapshot.valid = 0U;
						g_fault_detail_page = 0U;
						g_power_fault = 0U;    /* 最后释放总锁存，避免ISR看到半清状态 */
						if (primask == 0U) {__enable_irq();}
					}
                }
				else if((Key_val == KEY3_PRES) && (g_power_fault == 0U) && (AC_DC_State == 0U) && (ACDC_StartInterlock() == 0U))
				{
                    uint32_t primask = __get_PRIMASK();
                    HAL_StatusTypeDef start_status = HAL_OK;

                    /* 检查锁存与开启 PWM 之间不能插入软件故障中断。 */
                    __disable_irq();
                    if (g_power_fault == 0U)
                    {
                        Is_Ctrl = 0.0f;
                        g_acdc_pwm_m = 0.0f;
                        (void)ACDC_PWM_Out(0.0f);
                        start_status = HAL_HRTIM_SoftwareUpdate(&hhrtim1, HRTIM_TIMERUPDATE_E | HRTIM_TIMERUPDATE_A);
                        if (start_status == HAL_OK)
                        {
                            start_status = HAL_HRTIM_WaveformOutputStart(&hhrtim1,
                                HRTIM_OUTPUT_TE1 | HRTIM_OUTPUT_TE2 | HRTIM_OUTPUT_TA1 | HRTIM_OUTPUT_TA2);
                            if (start_status == HAL_OK) {AC_DC_State = 1U;}
                        }
                    }
                    if (primask == 0U) {__enable_irq();}
                    if (start_status != HAL_OK) {Error_Handler();}
				}
				else if(Key_val == KEY4_PRES)
				{
					AC_DC_State = 0;
                    Is_Ctrl = 0.0f;
					HAL_HRTIM_WaveformOutputStop(&hhrtim1, HRTIM_OUTPUT_TE1|HRTIM_OUTPUT_TE2);
					HAL_HRTIM_WaveformOutputStop(&hhrtim1, HRTIM_OUTPUT_TA1|HRTIM_OUTPUT_TA2);
				}
			break;
			case 1:                                       /* 三相三线PR逆变控制页 */
				if((Key_val == KEY1_PRES) && (g_power_fault == 0U))
				{
					if (DC_AC_State == 0U)
					{
						/* 停机时 KEY1 = 启动。母线联锁：需 Udc > Vll·√2/0.96 + 2V，
						 * 否则33.9V二极管预充母线上必然深度过调制 */
						float32_t start_bus_min = Vll_target * 1.4736f + 2.0f;
						if (Udc_ctrl > start_bus_min)
						{
							/* 三相桥臂预装载50%占空比，同步更新后一次性使能输出 */
							InverterProtection_Reset();
							INV_Reset(&INV);
							INV.vll_target_rms = Vll_target;
							svpwm_output_duty(0.5f, 0.5f, 0.5f, &INV.pwm, SVPWM_BRIDGE_INV3PH);
							if (HAL_HRTIM_SoftwareUpdate(&hhrtim1, INV_TIMUPDATE_ALL) != HAL_OK) {Error_Handler();}
							if (HAL_HRTIM_WaveformOutputStart(&hhrtim1, INV_OUTPUTS_ALL) != HAL_OK) {Error_Handler();}
							DC_AC_State = 1;
						}
						else
						{
							Menu_Noticef(3000U, "母线需高于 %.1fV", start_bus_min);
						}
					}
					else
					{
						/* 运行中 KEY1 = 开/闭环切换（LCD 的 CL: 标志），标定流程免烧录 */
						INV_SetClosedLoop(&INV, (uint8_t)(INV.closed_loop_en == 0U));
					}
				}
			break;
		}
        Menu_Poll(Mode);   /* 菜单引擎：10Hz限速+逐字段差分刷新，页面定义见 menu.c */
    }
}


/****************************初始化******************************/
void System_Init(void)
{
    HAL_Init();
    SystemClock_Config();

    MX_GPIO_Init();
    MX_CORDIC_Init();

    LCD_InitBegin();
    KEY_Init();

    MX_USART1_UART_Init(115200);

    MX_HRTIM1_Init();

    MX_DMA_Init();
    MX_ADC1_Init();
    MX_ADC2_Init();
    MX_ADC3_Init();
    MX_ADC4_Init();
    MX_ADC5_Init();

#if ENABLE_HW_OCP
    /* 仅在PE7电流飞线、阈值和极性均完成台架验证后启用。 */
    HW_OCP_Init();
#endif

    if (ADC_TestMapping() == 0U)
    {
        Error_Handler();
    }

	Meter_InitAll();
	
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

    (void)Board_CalibrateAdcOffsets();
    LCD_InitFinish();
}

/***************************采样任务*****************************/
static void ADC_MissionUpdate(void)
{
    Us = ((float32_t)ADC1_Data[ADC1_INDEX] - (float32_t)adc_offset_adc1)
         * ADC_FIXED_LSB_V * GRID_VOLTAGE_SENSE_GAIN;
    Is = ((float32_t)ADC2_Data[ADC2_INDEX] - (float32_t)adc_offset_adc2)
         * ADC_FIXED_LSB_V * GRID_CURRENT_SENSE_GAIN;
    Udc = ((float32_t)ADC3_Data[ADC3_INDEX] * ADC_FIXED_LSB_V - UDC_SENSE_BIAS_V)
          * UDC_VOLTAGE_SENSE_GAIN;

    /* 逆变线电压反馈：三线制只需 Uab、Ubc 两路（ADC4/PE14、ADC5/PE8） */
    Uab_inv = ((float32_t)ADC4_Data[ADC4_INDEX] - (float32_t)adc_offset_adc4)
              * ADC_FIXED_LSB_V * INV_UAB_SENSE_GAIN;
    Ubc_inv = ((float32_t)ADC5_Data[ADC5_INDEX] - (float32_t)adc_offset_adc5)
              * ADC_FIXED_LSB_V * INV_UBC_SENSE_GAIN;
    /* 三线制恒有 Uab + Ubc + Uca = 0；必须先重构瞬时量，再独立计算有效值。 */
    Uca_inv = -(Uab_inv + Ubc_inv);

    adc_frame_count++;//采样成功发布帧
}

/*
 * 200点滑动平均在20kHz下窗口恰为10ms，可连续陷除单相整流的100Hz母线纹波。
 * 与原来的非重叠块平均相比，输出每拍更新且群延迟由最坏10ms降到约5ms，
 * 因而能在3080uF母线跌到55V之前更早看见0→2A负载阶跃。
 */
static float32_t UdcMovingAverage_Update(float32_t sample)
{
    if (g_udc_avg.count < UDC_MOVING_AVG_SAMPLES)
    {
        g_udc_avg.samples[g_udc_avg.index] = sample;
        g_udc_avg.sum += sample;
        g_udc_avg.count++;
        g_udc_avg.index++;
        if (g_udc_avg.index >= UDC_MOVING_AVG_SAMPLES) {g_udc_avg.index = 0U;}
        return g_udc_avg.sum / (float32_t)g_udc_avg.count;
    }

    g_udc_avg.sum += sample - g_udc_avg.samples[g_udc_avg.index];
    g_udc_avg.samples[g_udc_avg.index] = sample;
    g_udc_avg.index++;
    if (g_udc_avg.index >= UDC_MOVING_AVG_SAMPLES) {g_udc_avg.index = 0U;}
    return g_udc_avg.sum * (1.0f / (float32_t)UDC_MOVING_AVG_SAMPLES);
}

/*
 * 固定60V目标的自适应外环：仅在母线欠压时平滑提高Kp/Ki；稳态和过压侧仍使用
 * 已验证的0.35/15。Ki变化前按比例换算积分状态，保持积分输出连续，避免增益调度
 * 本身制造网侧电流阶跃。最终输出仍受7A×PF动态限幅和原抗饱和逻辑约束。
 */
static void UdcAdaptiveGains_Update(float32_t reference, float32_t feedback)
{
    float32_t sag = reference - feedback;
    float32_t factor_request;
    float32_t alpha;
    float32_t kp_next;
    float32_t ki_next;
    float32_t old_ki = PID_UDC.ki;

    if (AC_DC_State == 0U)
    {
        g_udc_adapt_factor = 0.0f;
        PID_UDC.kp = UDC_LOOP_KP;
        PID_UDC.ki = UDC_LOOP_KI;
        g_udc_kp_active = UDC_LOOP_KP;
        g_udc_ki_active = UDC_LOOP_KI;
        return;
    }
    else
    {
        factor_request = clampf((sag - UDC_ADAPT_SAG_START_V) /
                                (UDC_ADAPT_SAG_FULL_V - UDC_ADAPT_SAG_START_V),
                                0.0f, 1.0f);
    }

    alpha = (factor_request > g_udc_adapt_factor) ?
            UDC_ADAPT_ATTACK_ALPHA : UDC_ADAPT_RELEASE_ALPHA;
    g_udc_adapt_factor += alpha * (factor_request - g_udc_adapt_factor);
    if (g_udc_adapt_factor < 0.0001f) {g_udc_adapt_factor = 0.0f;}

    kp_next = UDC_LOOP_KP + (UDC_ADAPT_KP_MAX - UDC_LOOP_KP) * g_udc_adapt_factor;
    ki_next = UDC_LOOP_KI + (UDC_ADAPT_KI_MAX - UDC_LOOP_KI) * g_udc_adapt_factor;

    /* 保持Ki·integral连续；只有比例项按设计随欠压立即增强。 */
    if ((old_ki > 0.001f) && (fabsf(ki_next - old_ki) > 0.0001f))
    {
        PID_UDC.integral *= old_ki / ki_next;
        PID_UDC.integral = clampf(PID_UDC.integral,
                                  PID_UDC.int_min, PID_UDC.int_max);
    }
    PID_UDC.kp = kp_next;
    PID_UDC.ki = ki_next;
    g_udc_kp_active = kp_next;
    g_udc_ki_active = ki_next;
}

/*
 * 三路线电压采用单输出周期滑动真有效值。ISR只维护平方和并发布均方值；
 * sqrtf放在10Hz菜单刷新中执行，因此不会给20kHz控制拍增加开方运算。
 */
static void InverterRms_Update(float32_t uab, float32_t ubc, float32_t uca,
                               float32_t fout_hz)
{
    uint16_t desired_window = (fout_hz < 45.0f) ?
                              INV_RMS_WINDOW_30HZ : INV_RMS_WINDOW_60HZ;
    uint16_t index;
    float32_t uab_sq = uab * uab;
    float32_t ubc_sq = ubc * ubc;
    float32_t uca_sq = uca * uca;

    if (g_inv_rms.window != desired_window)
    {
        g_inv_rms.sum_uab_sq = 0.0f;
        g_inv_rms.sum_ubc_sq = 0.0f;
        g_inv_rms.sum_uca_sq = 0.0f;
        g_inv_rms.index = 0U;
        g_inv_rms.count = 0U;
        g_inv_rms.window = desired_window;
        g_inv_uab_mean_sq = 0.0f;
        g_inv_ubc_mean_sq = 0.0f;
        g_inv_uca_mean_sq = 0.0f;
        g_inv_rms_valid = 0U;
    }

    index = g_inv_rms.index;
    if (g_inv_rms.count < g_inv_rms.window)
    {
        g_inv_rms.uab_sq[index] = uab_sq;
        g_inv_rms.ubc_sq[index] = ubc_sq;
        g_inv_rms.uca_sq[index] = uca_sq;
        g_inv_rms.sum_uab_sq += uab_sq;
        g_inv_rms.sum_ubc_sq += ubc_sq;
        g_inv_rms.sum_uca_sq += uca_sq;
        g_inv_rms.count++;
    }
    else
    {
        g_inv_rms.sum_uab_sq += uab_sq - g_inv_rms.uab_sq[index];
        g_inv_rms.sum_ubc_sq += ubc_sq - g_inv_rms.ubc_sq[index];
        g_inv_rms.sum_uca_sq += uca_sq - g_inv_rms.uca_sq[index];
        g_inv_rms.uab_sq[index] = uab_sq;
        g_inv_rms.ubc_sq[index] = ubc_sq;
        g_inv_rms.uca_sq[index] = uca_sq;
    }

    index++;
    if (index >= g_inv_rms.window) {index = 0U;}
    g_inv_rms.index = index;

    if (g_inv_rms.count >= g_inv_rms.window)
    {
        float32_t inv_window = 1.0f / (float32_t)g_inv_rms.window;
        g_inv_uab_mean_sq = g_inv_rms.sum_uab_sq * inv_window;
        g_inv_ubc_mean_sq = g_inv_rms.sum_ubc_sq * inv_window;
        g_inv_uca_mean_sq = g_inv_rms.sum_uca_sq * inv_window;
        __DMB();
        g_inv_rms_valid = 1U;
    }
}


/***************************控制任务*****************************/
static void Control_UpdateISR(void)
{
    uint8_t meter_updated;
    uint32_t is_raw;
    uint32_t udc_raw;

	ADC_MissionUpdate();

    /* 算法初始化完成前不运行控制；HRTIM 输出此时尚未由按键使能。 */
    if (g_control_ready == 0U) {return;}
    if (g_power_fault != 0U) {PowerStage_DisableAll(); return;}  // 过流封波
#if ENABLE_HW_OCP
    /* FLT2已先由硬件异步封波；这里补软件锁存和LCD故障来源。 */
    if (HW_OCP_Tripped() != 0U)
    {
        PowerStage_Trip(POWER_FAULT_HW_OCP, 0.0f);
        return;
    }
#endif
    /* 贴轨后工程量换算不可信，检查原始码，避免偏置掩盖贴轨。 */
    is_raw = ADC2_Data[ADC2_INDEX] & 0x0FFFU;
    if ((is_raw <= ACDC_ADC_RAIL_LOW) || (is_raw >= ACDC_ADC_RAIL_HIGH))
    {
        uint32_t limit = (is_raw <= ACDC_ADC_RAIL_LOW) ? ACDC_ADC_RAIL_LOW : ACDC_ADC_RAIL_HIGH;
        PowerStage_TripDetailed(POWER_FAULT_IS_RAIL, POWER_DETAIL_NONE,
                                (float32_t)is_raw, (float32_t)limit, 1U);
        return;
    }
    udc_raw = ADC3_Data[ADC3_INDEX] & 0x0FFFU;
    if ((udc_raw <= ACDC_ADC_RAIL_LOW) || (udc_raw >= ACDC_ADC_RAIL_HIGH))
    {
        uint32_t limit = (udc_raw <= ACDC_ADC_RAIL_LOW) ? ACDC_ADC_RAIL_LOW : ACDC_ADC_RAIL_HIGH;
        PowerStage_TripDetailed(POWER_FAULT_UDC_FB, POWER_DETAIL_UDC_ADC_RAIL,
                                (float32_t)udc_raw, (float32_t)limit, 1U);
        return;
    }

    if (fabsf(Is) >= SW_OCP_TRIP_CURRENT_A)
    {
        if (g_sw_ocp_count < SW_OCP_CONFIRM_SAMPLES){g_sw_ocp_count++;}
        if (g_sw_ocp_count >= SW_OCP_CONFIRM_SAMPLES){PowerStage_Trip(POWER_FAULT_SW_OCP, Is);return;}
    }
    else {g_sw_ocp_count = 0U;}
    if (Udc >= UDC_OVP_TRIP_V) {PowerStage_Trip(POWER_FAULT_UDC_OVP, Udc); return;}   // 母线软件过压封波
	
	meter_updated = MeterChannel_PushSample(&g_meter_us, Us);                  // 20kHz累加保留，显示快照仅在500ms窗口完成时读取
    meter_updated |= MeterChannel_PushSample(&g_meter_is, Is);
    meter_updated |= MeterChannel_PushSample(&g_meter_udc, Udc);
    InverterRms_Update(Uab_inv, Ubc_inv, Uca_inv, INV.fout_hz);
    if (meter_updated != 0U)
    {
        Meter_ReadForDisplay();
    }

	spll_sogi_func(&SOGI_US, Us);                                             // 锁相环，输出电网交流相位

	/* 实测功率因数 = P/S：P 用 10ms 块平均（Simple_LP 库），S 用仪表级有效值。
	 * LCD 显示 PF_meas 与功分仪对照，用于校准 PFC_PHASE_TRIM_DEG。 */
	BlockAvg_Run(&g_p_avg, Us * Is);
	if ((Us_meter > 1.0f) && (Is_meter > 0.05f))
	{
		PF_meas = clampf(g_p_avg.out / (Us_meter * Is_meter), -1.0f, 1.0f);
	}
	else
	{
		PF_meas = 0.0f;
	}

	/* 母线电压两级处理：
	 * Udc_ctrl —— 10ms滑动平均（恰好陷掉100Hz纹波），每拍更新且群延迟约5ms。
	 *             否则外环会把2ω纹波调制进电流基准，产生3次谐波；
	 *             低 PF 时视在功率增大→纹波增大→THD 随 PF 下降而恶化的主因之一。
	 * Udc_ff   —— 快速低通（≈700Hz），保留 100Hz 纹波作调制归一化分母，
	 *             实现逐拍线性化，消除"除以固定 Udc_target"带来的纹波调制失真。 */
	Udc_ctrl = UdcMovingAverage_Update(Udc);
	LP_Run(&g_udc_ff_lp, Udc);
	Udc_ff = g_udc_ff_lp.out;
	float32_t udc_div = clampf(Udc_ff, UDC_FF_MIN_V, UDC_FF_MAX_V);

    {
        float32_t pf_next = clampf(PF_cmd, PF_CMD_MIN, 1.0f);
        if (pf_next != PF)
        {
            PF = pf_next;
            tan_phi = sqrtf(1.0f - PF * PF) / PF;                            // PF指令改变时才重算，避免20kHz重复开方
        }
    }

	if(AC_DC_State == 1)                                                      // 双闭环整流（电压外环电流内环）
	{
        float32_t target = Udc_target;
        float32_t foldback_trip = UdcFoldbackTrip(target);
        float32_t peak_limit = IS_PEAK_LIMIT_A;
        float32_t integral_before;

		/* 电压基准软启动：从启动瞬间的实测母线电压斜坡爬向 Udc_target，
		 * 消除大误差阶跃（空载启动过冲触发 OVP 的根因） */
		float32_t ref_step = UDC_REF_SLEW_V_PER_S * 0.00005f;
		udc_ref_soft += clampf(target - udc_ref_soft, -ref_step, ref_step);
        if ((udc_ref_soft - Udc_ctrl) > UDC_TRACK_MAX_ERROR_V)
        {
            if (++g_udc_track_count >= UDC_TRACK_CONFIRM_SAMPLES)
            {
                PowerStage_TripDetailed(POWER_FAULT_UDC_FB, POWER_DETAIL_UDC_TRACK_LOSS,
                                        udc_ref_soft - Udc_ctrl, UDC_TRACK_MAX_ERROR_V,
                                        g_udc_track_count);
                return;
            }
        }
        else {g_udc_track_count = 0U;}
		UdcAdaptiveGains_Update(udc_ref_soft, Udc_ctrl);

        /*
         * 甩负载快速卸载：
         * 外环Udc_ctrl为10ms块平均，不能及时看见突升；这里直接使用逐拍Udc。
         * 动作后清除电压PI储能并把电流参考置零，保留电流环阻尼使Is快速回零。
         */
        if ((g_udc_fast_foldback == 0U) && (Udc >= foldback_trip))
        {
            g_udc_fast_foldback = 1U;
            PID_UDC.integral = 0.0f;
            PID_UDC.previous_error = 0.0f;
            QPR_Reset(&QPR_IS);
            QPR_Reset(&QPR_IS3);
            QPR_Reset(&QPR_IS5);
            QPR_Reset(&QPR_IS7);
        }
        else if ((g_udc_fast_foldback != 0U) &&
                 (Udc <= (target + UDC_FAST_FOLDBACK_RELEASE_V)))
        {
            g_udc_fast_foldback = 0U;
            QPR_Reset(&QPR_IS);
            QPR_Reset(&QPR_IS3);
            QPR_Reset(&QPR_IS5);
            QPR_Reset(&QPR_IS7);
        }

        /* 先保持启动限流，再线性提升整个电流参考矢量的峰值上限。 */
        if (g_acdc_start_ticks > 0U)
        {
            uint16_t ramp_left = (g_acdc_start_ticks > ACDC_START_RAMP_SAMPLES) ?
                                 ACDC_START_RAMP_SAMPLES : g_acdc_start_ticks;
            peak_limit -= (IS_PEAK_LIMIT_A - ACDC_START_LIMIT_A) *
                          ((float32_t)ramp_left / (float32_t)ACDC_START_RAMP_SAMPLES);
            g_acdc_start_ticks--;
        }
        integral_before = PID_UDC.integral;

        if (g_udc_fast_foldback == 0U)
        {
            float32_t ip_limit = peak_limit * PF;
            /* 执行限幅动态写入 PID（pid 库助手），让抗饱和看得见真实上下限，
             * 防止低PF限流/卸载时积分饱卷造成母线过冲或欠压拖尾 */
            pid_set_limits(&PID_UDC, 0.0f, ip_limit);
            ip_cmd = clampf(pid_controller(&PID_UDC, udc_ref_soft, Udc_ctrl),
                            0.0f, ip_limit);
            iq_limit = sqrtf(fmaxf(0.0f,
                                   peak_limit * peak_limit - ip_cmd * ip_cmd));
            iq_cmd = clampf(q_direction * fabsf(ip_cmd) * tan_phi, -iq_limit, iq_limit);
        }
        else
        {
            PID_UDC.integral = 0.0f;
            PID_UDC.previous_error = 0.0f;
            ip_cmd = 0.0f;
            iq_cmd = 0.0f;
        }

		float32_t cos_t = SOGI_US.cos_theta * g_trim_cos - SOGI_US.sin_theta * g_trim_sin;                               //相位微调：把采样/控制延迟与传感链路的固定滞后旋转掉
		float32_t sin_t = SOGI_US.sin_theta * g_trim_cos + SOGI_US.cos_theta * g_trim_sin;
		Is_target = ip_cmd * cos_t + iq_cmd * sin_t;                                                                     // 有功分量p + 无功分量q合成电流基准

		/*
		 * 保存四个QPR的谐振状态。若本拍调制量越过线性区，则输出仍正常限幅，
		 * 但撤销本拍状态更新，避免持续饱和期间谐振器储能越积越大。
		 * 未饱和时不回滚，因此稳态增益、相位、PF、THD和开关策略均保持不变。
		 */
		float32_t qpr1_z1 = QPR_IS.z1;
		float32_t qpr1_z2 = QPR_IS.z2;
		float32_t qpr3_z1 = QPR_IS3.z1;
		float32_t qpr3_z2 = QPR_IS3.z2;
		float32_t qpr5_z1 = QPR_IS5.z1;
		float32_t qpr5_z2 = QPR_IS5.z2;
		float32_t qpr7_z1 = QPR_IS7.z1;
		float32_t qpr7_z2 = QPR_IS7.z2;
		float32_t u_i = QPR_Update(&QPR_IS, Is_target, Is) + QPR_Update3(&QPR_IS3, &QPR_IS5, &QPR_IS7, Is_target, Is);   // PR库：3/5/7次谐波谐振并联

		float32_t m_ctrl = (Us - u_i) / udc_div;                              // 电网电压前馈 + 实测母线归一化
		/* 死区补偿：全桥两臂各损失 td/Tsw 的伏秒，方向由电流(用干净的基准)符号决定 */
		m_ctrl -= PFC_DTCOMP_M * clampf(Is_target * (1.0f / PFC_DTCOMP_BAND_A), -1.0f, 1.0f);
		Is_Ctrl = clampf(m_ctrl, -ACDC_PWM_MOD_LIMIT, ACDC_PWM_MOD_LIMIT);

		if ((m_ctrl > ACDC_PWM_MOD_LIMIT) || (m_ctrl < -ACDC_PWM_MOD_LIMIT))
		{
            /* 桥压已到限幅，撤销外环本拍增加的积分，允许原有积分减小。 */
            if ((g_udc_fast_foldback == 0U) && (PID_UDC.integral > integral_before))
            {
                PID_UDC.integral = integral_before;
            }
			QPR_IS.z1 = qpr1_z1;
			QPR_IS.z2 = qpr1_z2;
			QPR_IS3.z1 = qpr3_z1;
			QPR_IS3.z2 = qpr3_z2;
			QPR_IS5.z1 = qpr5_z1;
			QPR_IS5.z2 = qpr5_z2;
			QPR_IS7.z1 = qpr7_z1;
			QPR_IS7.z2 = qpr7_z2;
			g_pfc_mod_saturated = 1U;
			if (g_pfc_mod_sat_count < 0xFFFFU)
			{
				g_pfc_mod_sat_count++;
			}
		}
		else
		{
			g_pfc_mod_saturated = 0U;
			g_pfc_mod_sat_count = 0U;
		}
	}
	else                                                                      // 停机：复位控制器，防止旧状态在下次使能时冲击
	{
        g_udc_fast_foldback = 0U;
        g_udc_track_count = 0U;
		udc_ref_soft = Udc_ctrl;                                              // 基准跟踪实测母线，使能瞬间从当前电压起坡
		UdcAdaptiveGains_Update(udc_ref_soft, Udc_ctrl);
		PID_UDC.integral = 0.0f;
		PID_UDC.previous_error = 0.0f;
		QPR_Reset(&QPR_IS);
		QPR_Reset(&QPR_IS3);
        QPR_Reset(&QPR_IS5);
        QPR_Reset(&QPR_IS7);
		ip_cmd = 0.0f;
		iq_cmd = 0.0f;
		Is_target = 0.0f;
		Is_Ctrl = 0.0f;
		g_pfc_mod_saturated = 0U;
		g_pfc_mod_sat_count = 0U;
	}
	/* 整流全桥单极性倍频输出：E/A器件10kHz，桥差模等效20kHz。 */
	/* 保留当前台架使用的输出极性，快照记录实际下发的调制量。 */
	g_acdc_pwm_m = Is_Ctrl;
	ACDC_PWMCompare pwm_compare = ACDC_PWM_Out(g_acdc_pwm_m);

	/* ---------------- 三相三线 PR 逆变（与仿真同结构：αβ电容电压准PR + SVPWM） ---------------- */
	INV.vll_target_rms = Vll_target;
	INV_ControlISR(&INV, udc_div, Uab_inv, Ubc_inv, (DC_AC_State == 1U) ? 1U : 0U);
    if (InverterProtection_Update() != 0U) {return;}

	/* 动态采样点（hrtim_spwm 驱动层）：CMP3 放到本周期全部开关沿最大间隙的中点，
	 * 必须在整流与逆变的比较值都写完之后调用。 */
	ADC_TrigPoint_Update(pwm_compare, INV.pwm.ta, INV.pwm.tb, INV.pwm.tc, (DC_AC_State == 1U) ? 1U : 0U);
}

/* 任一路 DMA 错误都会留存位标志，但不再让 ADC4/ADC5 的异常冻结前三路测量。 */
void HAL_ADC_ErrorCallback(ADC_HandleTypeDef *hadc)
{
    if (hadc->Instance == ADC1) { adc_dma_error_mask |= (1U << 0); }
    else if (hadc->Instance == ADC2) { adc_dma_error_mask |= (1U << 1); }
    else if (hadc->Instance == ADC3) { adc_dma_error_mask |= (1U << 2); }
    else if (hadc->Instance == ADC4) { adc_dma_error_mask |= (1U << 3); }
    else if (hadc->Instance == ADC5) { adc_dma_error_mask |= (1U << 4); }

    /* 控制关键的 ADC1-3 任一 DMA 出错：该路 ConvCplt 永久消失，控制ISR与软件OCP
     * 一同停跑而 PWM 冻结在最后占空比——必须立即封波（ISR已死，仅置标志无效）。 */
    if ((adc_dma_error_mask & 0x07U) != 0U)
    {
        PowerStage_Trip(POWER_FAULT_ADC_DMA, (float32_t)(adc_dma_error_mask & 0x07U));
    }
}

/* ADC1~ADC3 都完成后运行控制；ADC4/ADC5 由同一触发采样但不参与凑帧，不得阻塞。 */
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
    static uint8_t measurement_mask = 0U;

    if (hadc->Instance == ADC1) {measurement_mask |= (1U << 0);}
    else if (hadc->Instance == ADC2) {measurement_mask |= (1U << 1);}
    else if (hadc->Instance == ADC3) {measurement_mask |= (1U << 2);}
	if (adc_offset_calibration_busy != 0U) {measurement_mask = 0U; return;}
    if (measurement_mask == 0x07U) {measurement_mask = 0U; Control_UpdateISR();}
}

static void Meter_InitAll(void)
{
    MeterStatus status;

    /* 交流电压有效值。 */
    status = MeterChannel_Init(&g_meter_us, METER_MODE_RMS, METER_WINDOW_SAMPLES, METER_FILTER_ALPHA, US_METER_DEADBAND_V);
    if (status != METER_STATUS_OK) {Error_Handler();}

    /* 交流电流有效值。 */
    status = MeterChannel_Init(&g_meter_is, METER_MODE_RMS, METER_WINDOW_SAMPLES, METER_FILTER_ALPHA, IS_METER_DEADBAND_A);
    if (status != METER_STATUS_OK) {Error_Handler();}

    /* 直流母线平均值。 */
    status = MeterChannel_Init(&g_meter_udc, METER_MODE_MEAN, METER_WINDOW_SAMPLES, METER_FILTER_ALPHA, UDC_METER_DEADBAND_V);
	if (status != METER_STATUS_OK) {Error_Handler();}

}

static void Meter_ReadForDisplay(void)
{
    if (MeterChannel_IsValid(&g_meter_us) != 0U)
    {
        Us_meter = MeterChannel_GetDisplayValue(&g_meter_us);
    }

    if (MeterChannel_IsValid(&g_meter_is) != 0U)
    {
        Is_meter = MeterChannel_GetDisplayValue(&g_meter_is);
    }

    if (MeterChannel_IsValid(&g_meter_udc) != 0U)
    {
        Udc_meter = MeterChannel_GetDisplayValue(&g_meter_udc);
    }

}

static inline float32_t clampf(float32_t x, float32_t min, float32_t max)
{
    if (x < min) return min;
    if (x > max) return max;
    return x;
}

/***************************错误处理***************************/
void Error_Handler(void)
{
    PowerStage_DisableAll();

    while (1)
    {
        HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_0);
        HAL_Delay(1000);
    }
}

void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1_BOOST);

    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    RCC_OscInitStruct.HSEState = RCC_HSE_ON;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    RCC_OscInitStruct.PLL.PLLM = RCC_PLLM_DIV2;
    RCC_OscInitStruct.PLL.PLLN = 85;
    RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
    RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
    RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;

    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
    {
        Error_Handler();
    }

    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK |
                                  RCC_CLOCKTYPE_SYSCLK |
                                  RCC_CLOCKTYPE_PCLK1 |
                                  RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
    {
        Error_Handler();
    }
}
