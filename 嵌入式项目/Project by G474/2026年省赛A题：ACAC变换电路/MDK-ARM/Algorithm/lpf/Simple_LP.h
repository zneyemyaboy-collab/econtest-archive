#ifndef G474_EDC_TMPLATE_SIMPLE_LP_H
#define G474_EDC_TMPLATE_SIMPLE_LP_H

#include "main.h"

/* ---------------- 一阶低通 ----------------
 * out = tao*out + (1-tao)*inp，tao 越接近 1 越慢。
 * 与截止频率近似关系（fc << fs 时）：tao ≈ 1 - 2π*fc*Ts。
 * 调用示例（20kHz 中断内，约 700Hz 低通滤母线电压开关噪声）：
 *     static hLP_Filter udc_lp = {50.f, 0.8f};   // {初值, tao}
 *     LP_Run(&udc_lp, Udc);                       // 结果取 udc_lp.out
 */
#define LP(tao) {0.f, tao}

typedef struct {
   float out;
   float tao;
} hLP_Filter;

void LP_Run(hLP_Filter *h, float inp);

/* ---------------- 定窗块平均（陷波器用法） ----------------
 * 每收满 N 个样本输出一次窗内平均，期间保持上一窗结果。
 * 取 N = fs/(2*f0)（半个工频周期，20kHz/50Hz 即 200）可完全陷掉
 * 100Hz 及其整数倍纹波——用于单相整流母线电压外环的反馈滤波，
 * 防止外环把 2ω 纹波调制进电流基准产生 3 次谐波。
 * 调用示例（20kHz 中断内）：
 *     static hBlockAvg udc_avg = BLKAVG(200);
 *     BlockAvg_Run(&udc_avg, Udc);   // 结果取 udc_avg.out（首窗完成前为 0，需自行兜底）
 */
#define BLKAVG(N) {0.f, 0.f, 0U, (N)}

typedef struct {
   float out;        /* 最近一个完整窗口的平均值 */
   float sum;        /* 当前窗口累加值 */
   uint16_t cnt;     /* 当前窗口已累样本数 */
   uint16_t N;       /* 窗口长度 */
} hBlockAvg;

void BlockAvg_Run(hBlockAvg *h, float inp);

#endif
