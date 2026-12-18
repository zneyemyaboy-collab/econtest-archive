/*
 * ============================================================
 *   自适应重复控制器(Repetitive Control) - APF专用适配版
 *   实现文件
 *
 *   算法: G_RC(z) = Kr * H_LP(z) * z^(-K) / (1 - Q*z^(-N))
 *   其中 N = Fq_measure (自适应调整的周期长度)
 *
 *   数据流:
 *     err[k] --> 存入Err缓冲区
 *     Err[k-K] --> LP滤波(tau) --> x Kr  --+
 *     Out[k-1] ------------------------ x Q --+--> Out[k] --> 存入Out缓冲区 --> return
 * ============================================================
 */

#include "Repetitive_Control.h"
#include "Simple_LP.h"

/* ======== 内部低通滤波器实例 ======== */
static hLP_Filter RC_LP_err = {0.f, LP_TAU};

/* ======== 频率测量状态变量 ======== */
static uint32_t re_Trigger_Flag = 0;
static uint32_t Fq_count = 0;
static uint32_t Fq_measure = RC_N_DEFAULT;

/* ======== 环形缓冲区 ======== */
static float RC_Err_seq[RC_BUF_SIZE];
static float RC_out_seq[RC_BUF_SIZE];
static uint32_t RC_Pointer = 0;

/* ======== 输出记录(用于调试/监控) ======== */
static float RC_last_out = 0.f;

/*
 * ============================================================
 *  Repetitive_Control_Init - 初始化所有内部状态
 *  调用时机: System_Init() 中, 在进入控制循环之前调用一次
 * ============================================================
 */
void Repetitive_Control_Init(void)
{
    uint32_t i;

    for (i = 0; i < RC_BUF_SIZE; i++)
    {
        RC_Err_seq[i] = 0.0f;
        RC_out_seq[i] = 0.0f;
    }

    RC_Pointer      = 0;
    Fq_count        = 0;
    Fq_measure      = RC_N_DEFAULT;
    re_Trigger_Flag = 0;
    RC_last_out     = 0.0f;

    RC_LP_err.out  = 0.0f;
    RC_LP_err.tao  = LP_TAU;
}

/*
 * ============================================================
 *  Repetitive_Control_Run - 执行一步重复控制计算
 *
 *  输入: err - 当前电流跟踪误差 (A)
 *  输出: out - RC控制量输出 (V)
 *
 *  必须在每个控制周期(每次TIM3中断)中调用一次!
 * ============================================================
 */
float Repetitive_Control_Run(float err)
{
    float err_k;
    float out_k;
    float out;
    uint32_t idx_delay;
    uint32_t idx_current;

    /* 安全保护: Fq_measure不能为0或超过缓冲区大小 */
    if (Fq_measure == 0 || Fq_measure > RC_BUF_SIZE)
    {
        Fq_measure = RC_N_DEFAULT;
    }

    /* 当前写入位置 */
    idx_current = RC_Pointer;

    /* K拍前的读取位置(相位超前补偿) */
    idx_delay = (RC_Pointer + (uint32_t)RC_K) % Fq_measure;

    /* 从K拍前读取历史误差 */
    err_k = RC_Err_seq[idx_delay];

    /* 从当前位置读取上一拍的输出 */
    out_k = RC_out_seq[idx_current];

    /* 对延迟误差进行一阶低通滤波, 滤除高频噪声分量 */
    LP_Run(&RC_LP_err, err_k);

    /*
     * ★★★ RC核心差分方程 ★★★
     * out[k] = Q * out[k-1] + Kr * LP(err[k-K])
     *
     * 第一项: 记忆衰减项 - 上周期同相位输出的衰减版本
     * 第二项: 误差校正项 - K拍前误差经LP滤波后的放大版本
     */
    out = RC_Q * out_k + RC_Kr * RC_LP_err.out;

    /* 输出硬限幅 */
    if (out > RC_MAX_OUT)
    {
        out = RC_MAX_OUT;
    }
    else if (out < -RC_MAX_OUT)
    {
        out = -RC_MAX_OUT;
    }

    /* 更新环形缓冲区: 存储当前输出和当前误差 */
    RC_out_seq[idx_current] = out;
    RC_Err_seq[idx_current] = err;

    /* 指针前进(模Fq_measure实现环形) */
    RC_Pointer = (RC_Pointer + 1) % Fq_measure;

    /* 记录本次输出供外部查询 */
    RC_last_out = out;

    return out;
}

/*
 * ============================================================
 *  RC_Fqcounter - 电网频率自适应测量
 *
 *  功能: 通过检测电网电压过零点来测量实际工频周期长度,
 *        动态更新Fq_measure使RC自动适应电网频率波动
 *
 *  输入: vin - 当前时刻的电网电压采样值(V)
 *
 *  调用时机: 每个控制周期(与Repetitive_Control_Run同级调用)
 *
 *  工作原理:
 *    使用双阈值滞回比较器检测us的正向过零(+4V)和负向过零(-4V),
 *    统计两个正过零之间的采样计数作为周期长度.
 *    仅当新测量的值在合法容差范围内时才更新Fq_measure.
 * ============================================================
 */
void RC_Fqcounter(float vin)
{
    if (re_Trigger_Flag == 0)
    {
        /* 等待正向过零: 电压从负变正, 超过+阈值 */
        if (vin > US_POS_THRESHOLD)
        {
            re_Trigger_Flag = 1;

            /* 合法性检查: 新测量的周期必须在容差范围内才采纳 */
            if ((Fq_count >= FQ_VALID_LO) && (Fq_count <= FQ_VALID_HI))
            {
                Fq_measure = Fq_count;
            }
            /* 不合法则保持上一次的有效值 */

            Fq_count = 0;  /* 重置计数, 开始新一轮周期计数 */
        }
    }
    else
    {
        /* 已进入正半周, 等待负向过零复位 */
        if (vin < US_NEG_THRESHOLD)
        {
            re_Trigger_Flag = 0;
        }
    }

    /* 每次调用计数+1 */
    Fq_count++;
}

/*
 * ============================================================
 *  RC_Get_Period - 获取当前RC周期长度(用于调试/LCD显示)
 * ============================================================
 */
uint32_t RC_Get_Period(void)
{
    return Fq_measure;
}

/*
 * ============================================================
 *  RC_Get_LastOut - 获取最近一次RC输出值(用于调试/DAC输出)
 * ============================================================
 */
float RC_Get_LastOut(void)
{
    return RC_last_out;
}
