#ifndef __PR_H
#define __PR_H

#include "arm_math.h"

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

/* 停机、故障或重新投入前清空谐振器历史量，避免旧状态造成电压突跳。 */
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
