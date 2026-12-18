#ifndef REPETITIVE_CONTROL_H
#define REPETITIVE_CONTROL_H

#include "main.h"

/*
 * ============================================================
 *   自适应重复控制器(Repetitive Control) - APF专用适配版
 *   基于 Internal Model Principle (内模原理)
 *   适配目标系统: STM32G4 @ 170MHz, DC Bus = 48V
 * ============================================================
 *
 * 【当前系统参数 - 请根据实际情况修改此区域】
 *   CTRL_FREQ_HZ    : 控制回路执行频率(Hz), 即TIM3中断频率
 *   GRID_FREQ_HZ    : 电网基波频率(Hz), 通常50Hz
 *   DC_BUS_VOLTAGE  : 直流母线电压(V)
 *
 * 【自动计算量】
 *   RC_N_DEFAULT    : 每工频周期的采样数 = CTRL_FREQ / GRID_FREQ
 *   FQ_VALID_LO/HI  : 频率测量的合法范围(+-容差%)
 */

/* ======== ★ 用户配置区域 - 请根据实际硬件修改 ======== */
#define CTRL_FREQ_HZ       20000   /* TIM3中断频率(Hz), 必须与实际一致! ★ 已修正为20kHz */
#define GRID_FREQ_HZ       50      /* 电网基波频率(Hz) */
#define DC_BUS_VOLTAGE     48.0f   /* 直流母线电压(V) */
#define FQ_TOLERANCE_PCT   10      /* 频率测量容差百分比(%) */

/* ======== 自动派生参数(勿手动修改)======== */
#define RC_N_DEFAULT       (CTRL_FREQ_HZ / GRID_FREQ_HZ)
#define FQ_VALID_LO        (RC_N_DEFAULT * (100 - FQ_TOLERANCE_PCT) / 100)
#define FQ_VALID_HI        (RC_N_DEFAULT * (100 + FQ_TOLERANCE_PCT) / 100)

/* ======== 缓冲区最大长度(预留余量) ======= */
#define RC_BUF_SIZE        ((int)(RC_N_DEFAULT * 2) + 16)

/*
 * ======== RC核心控制参数 ========
 *  Q  : 衰减因子(0.95~0.999), 越接近1精度越高但稳定性裕度降低
 * Kr : 重复控制增益(0.1~1.0), 越大收敛越快但过大会振荡
 *      ★ 三角波问题修复: 从0.40提高到0.55, 增强谐波驱动力
 * K  : 相位超前补偿拍数(1~N-1), 必须 < N, 推荐 N/4 ~ N/3
 * MAX_OUT : 输出限幅(Volt)
 *           ★ 三角波问题修复: 从DC*0.20(9.6V)提高到DC*0.375(18V)
 *           原值太小导致RC无法提供足够的高次谐波驱动能力
 */

#define RC_Q               0.96f
#define RC_Kr              0.86f       /* 原0.40, 提高以增强谐波跟踪 */
#define RC_K               ((int)(RC_N_DEFAULT / 3))
#define RC_MAX_OUT         (DC_BUS_VOLTAGE * 0.5f)   /* 原0.20, 提高! */

/*
 * ======== 频率测量参数 ========
 */

#define US_POS_THRESHOLD   4.0f
#define US_NEG_THRESHOLD  -4.0f

/*
 * ======== 内部低通滤波器参数 ========
 */

#define LP_TAU             0.95f

/* ======== 函数接口声明 ======== */
void    Repetitive_Control_Init(void);
float   Repetitive_Control_Run(float err);
void    RC_Fqcounter(float vin);
uint32_t RC_Get_Period(void);
float   RC_Get_LastOut(void);

#endif /* REPETITIVE_CONTROL_H */
