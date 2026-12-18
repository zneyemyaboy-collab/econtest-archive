#define QPR_NO_FAST_MACRO
#include "PR.h"

void QPR_Init(QPRController *ctrl,
              float32_t Kp,
              float32_t Kr,
              float32_t w0,
              float32_t wc,
              float32_t Ts)
{
    ctrl->Kp = Kp;
    ctrl->Kr = Kr;
    ctrl->w0 = w0;
    ctrl->wc = wc;
    ctrl->Ts = Ts;

    /*
     * 系数只在初始化时计算一次。ISR 更新路径仅存储并使用
     * float32_t,避免在 M4F 上进行软件 double 运算。
     */
    const double a = 2.0 / (double)Ts;
    const double a_sq = a * a;
    const double w0_d = (double)w0;
    const double wc_d = (double)wc;
    const double w0_sq = w0_d * w0_d;
    const double b0 = 2.0 * (double)Kr * wc_d * a;

    const double a0 = a_sq + 2.0 * wc_d * a + w0_sq;
    const double a1 = -2.0 * a_sq + 2.0 * w0_sq;
    const double a2 = a_sq - 2.0 * wc_d * a + w0_sq;

    ctrl->b0 = (float32_t)(b0 / a0);
    ctrl->fb1 = (float32_t)(-a1 / a0);
    ctrl->fb2 = (float32_t)(-a2 / a0);

    ctrl->z1 = 0.0f;
    ctrl->z2 = 0.0f;
}

float32_t QPR_Update(QPRController *ctrl, float32_t ref, float32_t fdb)
{
    return QPR_UpdateFast(ctrl, ref, fdb);
}
