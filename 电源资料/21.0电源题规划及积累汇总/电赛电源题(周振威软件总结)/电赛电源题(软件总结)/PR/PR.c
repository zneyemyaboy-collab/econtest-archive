#include "PR.h"

void QPR_Init(QPRController *controller, float Kp, float Kr, float wc, float w0, float Ts) 
{
    controller->Kp = Kp;
    controller->Kr = Kr;
    controller->wc = wc;
    controller->w0 = w0;
    controller->Ts = Ts;

    // 计算离散化系数
    float Ts_sq = Ts * Ts;
    controller->D0 = 4.0f / Ts_sq + 4.0f * wc / Ts + w0 * w0;
    controller->a1 = (-8.0f / Ts_sq + 2.0f * w0 * w0) / controller->D0;
    controller->a2 = (4.0f / Ts_sq - 4.0f * wc / Ts + w0 * w0) / controller->D0;
    controller->cx0 = (4.0*controller->Kp + controller->Ts*controller->Ts*controller->Kp*controller->w0*controller->w0 + 4.0*controller->Ts*controller->Kp*controller->wc + 4.0*controller->Ts*controller->Kr*controller->wc)/(controller->Ts*controller->Ts*controller->w0*controller->w0 + 4.0*controller->wc*controller->Ts + 4.0);
    controller->cx1 = (2.0*controller->Kp*controller->Ts*controller->Ts*controller->w0*controller->w0 - 8.0*controller->Kp)/(controller->Ts*controller->Ts*controller->w0*controller->w0 + 4.0*controller->wc*controller->Ts + 4.0);
    controller->cx2 = (4.0*controller->Kp+controller->Ts*controller->Ts*controller->Kp*controller->w0*controller->w0- 4.0*controller->Ts*controller->Kp*controller->wc - 4.0*controller->Ts*controller->Kr*controller->wc)/(controller->Ts*controller->Ts*controller->w0*controller->w0 + 4.0*controller->wc*controller->Ts + 4.0);
    
    // 初始化状态变量
    controller->e_prev1 = 0.0f;
    controller->e_prev2 = 0.0f;
    controller->y_prev1 = 0.0f;
    controller->y_prev2 = 0.0f;
}

float QPR_Update(QPRController *controller, float NowValue, float AimValue) 
{
    float error = AimValue - NowValue;
     
    // 计算谐振部分输出    
    float y_resonant = -(controller->a1)*(controller->y_prev1) - controller->a2*(controller->y_prev2) + controller->cx0*(error) + controller->cx1*(controller->e_prev1) + controller->cx2*(controller->e_prev2);

    // 总输出 = 比例项 + 谐振项
    float output = controller->Kp * error + y_resonant;

    // 更新误差状态
    controller->e_prev2 = controller->e_prev1;
    controller->e_prev1 = error;

    // 更新谐振输出状态
    controller->y_prev2 = controller->y_prev1;
    controller->y_prev1 = y_resonant;

    return output;
}
