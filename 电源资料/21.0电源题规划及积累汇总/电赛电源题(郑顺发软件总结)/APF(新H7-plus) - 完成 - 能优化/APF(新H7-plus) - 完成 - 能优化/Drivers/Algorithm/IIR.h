#ifndef _IIR_H
#define _IIR_H
#include "sys.h"

#define PI 3.1415926
// 滤波器结构体
typedef struct {
    // 滤波器系数
    float b0, b1, b2;  // 分子系数
    float a1, a2;       // 分母系数 (a0 归一化为1)
    
    // 状态变量
    float w1, w2;       // 延迟线状态
} IIRFilter;
void IIR_LowPass_Init(IIRFilter* filter, float sampleFreq, float cutoffFreq);
float IIR_Filter_Update(IIRFilter* filter, float input);
#endif