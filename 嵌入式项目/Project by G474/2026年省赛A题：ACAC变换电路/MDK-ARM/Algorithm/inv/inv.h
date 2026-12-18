#ifndef __INV_H
#define __INV_H

#include "stm32g4xx_hal.h"
#include "arm_math.h"
#include "PR.h"          /* 准PR控制器（QPR_Init/QPR_UpdateError/QPR_Reset） */
#include "svpwm.h"       /* Clarke/反Clarke、min-max零序、占空比输出（SVPWM_T） */
#include "Simple_LP.h"   /* 一阶低通 hLP_Filter（反馈自检的慢速滤波） */

/*
 * 三相三线 PR 逆变控制。
 *
 * 电压环采用“2025年国赛A题：能量回馈的变流器负载实验装置”的方案：
 *   1. 由 Uab、Ubc 重构静止坐标系电压 Vα、Vβ；
 *   2. Vα*、Vβ* 分别经过准 PR 电压环；
 *   3. 输出 = 电压基准前馈 + INV_QPR_GAIN × QPR修正；
 *   4. αβ 电压指令经连续SVPWM或低侧钳位DPWMMIN输出三相占空比。
 *
 * 针对本工程保留的适配：
 *   - 三相逆变桥使用 HRTIM F/D/C，不照搬供体的 E/A/B；
 *   - 使用实测母线电压归一化，而不是供体写死的 50V；
 *   - QPR中心频率随 30/60Hz 档位同步更新；
 *   - 保留软启动、反馈自检、调制矢量限幅和QPR抗饱和保护。
 *
 * 调用示例（集成方式见 main.c）：
 *   初始化：      INV_Init(&INV);
 *   启动（主循环）：INV_Reset(&INV);
 *                 svpwm_output_duty(0.5f,0.5f,0.5f,&INV.pwm,SVPWM_BRIDGE_INV3PH); // 预装载50%
 *                 HAL_HRTIM_SoftwareUpdate(&hhrtim1, INV_TIMUPDATE_ALL);
 *                 HAL_HRTIM_WaveformOutputStart(&hhrtim1, INV_OUTPUTS_ALL);
 *                 DC_AC_State = 1;
 *   每拍（20kHz中断）：INV_ControlISR(&INV, udc_div, Uab, Ubc, DC_AC_State==1U);
 *   停止：        DC_AC_State = 0; HAL_HRTIM_WaveformOutputStop(...); INV_Reset(&INV);
 *
 * 反馈：三线制只需两个线电压 Uab、Ubc（ADC4/PE14、ADC5/PE8）：
 *   相电压 va = (2·Uab + Ubc)/3，vb = (Ubc − Uab)/3（零序不可观也无需控制），
 *   再经库函数 clarke_transform 得 αβ。
 */

/* ------------------ 硬件映射（按实际 PCB 核对！） ------------------ */
/* 三相桥臂经 svpwm.c 输出到 F/D/C：a相=Timer F(PC6/7)  b相=Timer D(PB14/15)
 * c相=Timer C(PB12/13)（对应 SVPWM_BRIDGE_INV3PH，勿用 E/A/B——那是整流桥）。
 * 下面两个宏给 main.c 的输出使能/停止/同步更新用。 */
#define INV_TIMUPDATE_ALL     (HRTIM_TIMERUPDATE_C | HRTIM_TIMERUPDATE_D | HRTIM_TIMERUPDATE_F)
#define INV_OUTPUTS_ALL       (HRTIM_OUTPUT_TC1 | HRTIM_OUTPUT_TC2 | \
                                HRTIM_OUTPUT_TD1 | HRTIM_OUTPUT_TD2 | \
                               HRTIM_OUTPUT_TF1 | HRTIM_OUTPUT_TF2)

/* 线电压传感器比例（一次侧V / ADC引脚V）。默认按 Us 通道同款差分探头假设。
 * 标定方法（LCD Mode2 页已同屏显示 Vab_rms / Vbc_rms）：
 *   1. 切到开环：确认 LCD 显示 CL:0（运行中按 KEY1 可随时切换，无需改宏烧录）；
 *   2. Mode2 启动逆变，输出任意幅值（如 Vll_tag=15V）；
 *   3. 真有效值万用表量 a-b、b-c 线电压，与 LCD 读数对比：
 *        新增益 = 旧增益 × (万用表读数 / LCD读数)，两通道分别修正；
 *   4. 开环下换两个 Vll_tag 档位复核线性，一致后运行中按 KEY1 切回闭环(CL:1)。
 * 不接传感器时保持开环。
 * ★红线一：严禁在闭环(INV_CLOSED_LOOP=1)状态下标定！闭环把"单片机以为的
 *   电压"钉在目标值，LCD 永远显示 24V、不含任何标定信息；此时改增益只会
 *   反向推动真实输出（增益改小→实测升高），2026-07-28 实测 19V↔41V 来回飘
 *   就是这么来的。标定必须开环，显示值才随增益一比一变化。
 * ★红线二：修正系数应在 ±20% 以内（分压容差量级）。若像 2026-07-28 那样
 *   算出 ×7.3，说明该通道硬件断路/接错——那 3V 是串扰不是信号，标定放大的
 *   是垃圾，闭环会追着假反馈把三相拉失衡（实测 21/24/25V、网侧 8.9A、PF 0.78）。
 *   此时必须修硬件后重新标定，严禁用增益"修"硬件故障。 */

/* 上电默认环路模式：1=闭环（αβ电容电压准PR，与仿真一致） 0=纯前馈开环。
 * 运行中可在 Mode2 页按 KEY1 随时切换（LCD 的 CL: 标志显示当前模式），
 * 标定流程不再需要改宏重烧。标定期间/传感器未就绪默认 0 更安全；
 * 标定验收通过后可改 1 作为开机默认。 */
 
#define INV_CLOSED_LOOP       0

/*
 * 三相逆变调制模式。
 * DPWMMIN每拍把电压最小相钳到下母线，默认启用以减少开关损耗；
 * 如需做同工况A/B对比，只需把INV_MODULATION_DEFAULT改为INV_MOD_SVPWM后重编译。
 */
typedef enum
{
    INV_MOD_SVPWM = 0,
    INV_MOD_DPWM_MIN = 1
} InvModulationMode;

/* 反馈与饱和故障采用位标志，封波快照据此给出明确原因。 */
#define INV_FB_FAULT_MAG_LOSS       0x01U
#define INV_FB_FAULT_POLARITY       0x02U
#define INV_FB_FAULT_NOT_ARMED      0x04U

#define INV_SAT_REASON_NONE         0x00U
#define INV_SAT_REASON_QPR_LIMIT    0x01U
#define INV_SAT_REASON_VECTOR_LIMIT 0x02U

#define INV_MODULATION_DEFAULT  INV_MOD_DPWM_MIN

/* ------------------ 控制参数（与仿真 InitializationCommands 一致） ------------------ */
#define INV_TS                5.0e-5f          /* 控制周期 = 20 kHz */
#define INV_F0                60.0f
#define INV_FOUT_DEFAULT_HZ   60.0f
#define INV_W0                (6.2831853f * INV_F0)
#define INV_VLL_DEFAULT_RMS   32.0f            /* 线电压有效值目标（仿真 Vll_rms） */
#define INV_VLL_MIN_RMS       3.0f
#define INV_VLL_MAX_RMS       35.0f            /* SVPWM 下 Vll_rms ≤ Udc/√2，50V 母线留裕量 */
#define INV_RAMP_TC           0.08f            /* 60Hz软起动一阶惯性时间常数（保持原行为） */
#define INV_RAMP_TIME_30HZ    1.0f             /* 30Hz线性缓升时间；阻性2A负载预接时约0→2A/1s */

/* 30Hz台架幅值校准：原实测31.7V，内部参考乘32/31.7后回到32V   。
 * 仅影响30Hz逆变参考；60Hz、ADC标定和整流控制路径均保持不变。 */
#define INV_VREF_GAIN_30HZ    (32.0f / 31.7f *32.0f /32.043f)
#define INV_VREF_GAIN_60HZ    1.0f

#define INV_QPR_KP            0.2f             /* 供体工程电压环参数 */
#define INV_QPR_KR            200.0f
#define INV_QPR_WC            2.0f
#define INV_QPR_GAIN          0.01569f        /* 供体工程QPR输出缩放系数 */
#define INV_QPR_CORR_LIMIT_PU 0.30f            /* 单轴修正限幅，占实测母线比例 */
#define INV_CMD_PHASE_MAX_PU  0.554f           /* 0.96/√3，SVPWM线性区相电压峰值 */
#define INV_DPWM_ENABLE_PU    0.12f            /* 指令矢量超过0.12·Udc才进入DPWM，保护低压软启动 */
#define INV_DPWM_DISABLE_PU   0.08f            /* 退出回差，防阈值附近逐拍切换调制方式 */

/* 反馈自检慢速低通：tao=1-2π·fc·Ts，fc≈2Hz@20kHz → 0.9994 */
#define INV_CHK_LP_TAO        0.9994f
#define INV_FB_ARM_TIMEOUT    400U              /* 闭环请求后允许20ms完成反馈确认 */

typedef struct
{
    float32_t theta;              /* 内部振荡器相位 [0, 2π) */
    float32_t ramp;               /* 软起动系数 0..1（一阶惯性逼近） */
    float32_t vll_target_rms;     /* 线电压有效值目标 */

    QPRController qpr_alpha;
    QPRController qpr_beta;

    SVPWM_T pwm;                  /* 三相占空比（svpwm_output_duty 的输出记录） */

    /* 反馈有效性自检：
     * fb_ok    —— 反馈已确认（幅值窗口 + 两轴相关极性均正确），闭环才投入；
     * fb_fault —— 反馈丢失/极性错误/软起动完成仍未确认，锁存并保持纯前馈。 */
    hLP_Filter fb_mag_lp;         /* |vα_m|+|vβ_m| 低通 */
    hLP_Filter ref_mag_lp;        /* |vα_ref|+|vβ_ref| 低通 */
    hLP_Filter dot_a_lp;          /* vα_m·vα_ref 低通：相关极性校验 */
    hLP_Filter dot_b_lp;
    uint8_t   fb_ok;
    uint8_t   fb_fault;
    uint8_t   fb_fault_reason;      /* INV_FB_FAULT_* 位组合 */
    uint8_t   closed_loop_en;     /* 运行时环路模式(1=闭环)，上电取 INV_CLOSED_LOOP，KEY1 切换 */
    InvModulationMode modulation_mode; /* 三相调制模式：连续SVPWM或低侧钳位DPWMMIN */
    uint8_t   dpwm_active;        /* 当前拍实际采用DPWM；软启动低调制度阶段为0 */
    uint16_t  fb_arm_count;
 
    /* 观测/调试量 */
    float32_t valpha_ref, vbeta_ref;
    float32_t valpha_meas, vbeta_meas;
    float32_t valpha_corr, vbeta_corr;
    float32_t valpha_corr_raw, vbeta_corr_raw;
    float32_t cmd_mag_before_limit;
    float32_t cmd_mag_limit;
    float32_t qpr_corr_limit;
    uint8_t   cmd_saturated;
    uint8_t   cmd_sat_reason;       /* INV_SAT_REASON_* 位组合 */
	
	float32_t fout_hz;
	float32_t omega_out;
	
} InvController;

void INV_Init(InvController *inv);
void INV_Reset(InvController *inv);
void INV_SetClosedLoop(InvController *inv, uint8_t en);
void INV_SetModulation(InvController *inv, InvModulationMode mode);
void INV_ControlISR(InvController *inv, float32_t udc, float32_t uab, float32_t ubc, uint8_t run);
void INV_SetFrequency(InvController *inv, float32_t freq_hz);

#endif
