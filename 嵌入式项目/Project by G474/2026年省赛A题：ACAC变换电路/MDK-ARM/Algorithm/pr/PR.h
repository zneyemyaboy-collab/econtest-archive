#ifndef __PR_H
#define __PR_H

#include "arm_math.h"

/* 准PR（比例 + 准谐振）控制器，Tustin 双线性离散化。
 * 传递函数：G(s) = Kp + 2·Kr·wc·s / (s² + 2·wc·s + w0²)
 *   谐振中心(w0)增益 = Kp + Kr；wc 为谐振带宽(rad/s)，越大越抗频率漂移。
 *
 * 调用示例一（整流电流环：基波 + 3/5/7 次谐波补偿，20kHz）：
 *     QPR_Init(&QPR_IS,  15.f, 1000.f, 2*PI*50,  10.f, 50e-6f);
 *     QPR_Init(&QPR_IS3, 0.f,  300.f,  2*PI*150, 10.f, 50e-6f);  // 谐波谐振器 Kp 给 0
 *     QPR_Init(&QPR_IS5, 0.f,  300.f,  2*PI*250, 10.f, 50e-6f);  // （比例增益只留在基波上）
 *     QPR_Init(&QPR_IS7, 0.f,  300.f,  2*PI*350, 10.f, 50e-6f);
 *     每拍：u = QPR_Update(&QPR_IS, ref, fbk)
 *             + QPR_Update3(&QPR_IS3, &QPR_IS5, &QPR_IS7, ref, fbk);
 *
 * 调用示例二（逆变电压环，参数取自 PLECS 仿真）：
 *     QPR_Init(&qpr_alpha, 0.03f, 6.0f, 2*PI*50, 5.0f, 50e-6f);
 *     u = v_ref + QPR_UpdateError(&qpr_alpha, v_ref - v_meas);   // 基准前馈 + PR修正
 *
 * 停机/重新使能前务必 QPR_Reset(&xxx)，防止旧谐振状态首拍冲击。 */

typedef struct {
    float32_t Kp;
    float32_t Kr;
    float32_t wc;
    float32_t w0;
    float32_t Ts;

    /* 谐振部分的归一化转置 DF-II 系数。 */
    float32_t b0;
    float32_t fb1;
    float32_t fb2;

    /* 谐振状态量。保持为 float32_t 以便始终使用 M4F 的 FPU。 */
    float32_t z1;
    float32_t z2;
} QPRController;

void QPR_Init(QPRController *ctrl, float32_t Kp, float32_t Kr, float32_t w0, float32_t wc, float32_t Ts);
float32_t QPR_Update(QPRController *ctrl, float32_t ref, float32_t fdb);

/* 清空谐振状态（停机/重新使能前调用，防止旧状态导致首拍冲击） */
__STATIC_FORCEINLINE void QPR_Reset(QPRController *ctrl)
{
    ctrl->z1 = 0.0f;
    ctrl->z2 = 0.0f;
}

__STATIC_FORCEINLINE float32_t QPR_UpdateError(QPRController *ctrl, float32_t e)
{
    const float32_t b0e = ctrl->b0 * e;
    const float32_t yr = b0e + ctrl->z1;

    ctrl->z1 = ctrl->fb1 * yr + ctrl->z2;
    ctrl->z2 = -b0e + ctrl->fb2 * yr;

    return ctrl->Kp * e + yr;
}

__STATIC_FORCEINLINE float32_t QPR_UpdateFast(QPRController *ctrl, float32_t ref, float32_t fdb)
{
    return QPR_UpdateError(ctrl, ref - fdb);
}

__STATIC_FORCEINLINE float32_t QPR_Update3(QPRController *ctrl0,
                                           QPRController *ctrl1,
                                           QPRController *ctrl2,
                                           float32_t ref,
                                           float32_t fdb)
{
    const float32_t e = ref - fdb;

    return QPR_UpdateError(ctrl0, e)
         + QPR_UpdateError(ctrl1, e)
         + QPR_UpdateError(ctrl2, e);
}

#ifndef QPR_NO_FAST_MACRO
#define QPR_Update(ctrl, ref, fdb) QPR_UpdateFast((ctrl), (ref), (fdb))
#endif

#endif
