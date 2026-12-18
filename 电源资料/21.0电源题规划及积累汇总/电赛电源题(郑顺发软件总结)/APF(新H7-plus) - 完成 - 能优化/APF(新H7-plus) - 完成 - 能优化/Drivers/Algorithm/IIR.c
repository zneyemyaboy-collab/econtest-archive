#include <math.h>
#include "IIR.h"
/**
 * @brief 初始化二阶IIR低通滤波器
 * 
 * @param filter 滤波器结构体指针
 * @param sampleFreq 采样频率(Hz)
 * @param cutoffFreq 截止频率(Hz)
 */
void IIR_LowPass_Init(IIRFilter* filter, float sampleFreq, float cutoffFreq) {
    // 计算截止频率的角频率(归一化)
    const float omega = 2.0f * PI * cutoffFreq / sampleFreq;
    
    // 计算Q值(这里设为0.7071，对应Butterworth响应)
    const float Q = 0.7071f;
    
    // 计算中间变量
    const float alpha = sin(omega) / (2.0f * Q);
    const float cos_w = cos(omega);
    
    // 计算双线性变换系数
    const float b0 = (1.0f - cos_w) / 2.0f;
    const float b1 = 1.0f - cos_w;
    const float b2 = b0;
    const float a0 = 1.0f + alpha;
    const float a1 = -2.0f * cos_w;
    const float a2 = 1.0f - alpha;
    
    // 归一化系数
    filter->b0 = b0 / a0;
    filter->b1 = b1 / a0;
    filter->b2 = b2 / a0;
    filter->a1 = a1 / a0;
    filter->a2 = a2 / a0;
    
    // 初始化状态变量
    filter->w1 = 0.0f;
    filter->w2 = 0.0f;
}

/**
 * @brief 执行IIR滤波计算
 * 
 * @param filter 滤波器结构体指针
 * @param input 输入样本值
 * @return float 滤波后的输出值
 */
float IIR_Filter_Update(IIRFilter* filter, float input) {
    // 计算中间值 (直接II型结构)
    const float w0 = input - filter->a1 * filter->w1 - filter->a2 * filter->w2;
    
    // 计算输出
    const float output = filter->b0 * w0 + filter->b1 * filter->w1 + filter->b2 * filter->w2;
    
    // 更新状态变量
    filter->w2 = filter->w1;
    filter->w1 = w0;
    
    return output;
}

//// ===================== 使用示例 =====================
//int main() {
//    IIRFilter lpf;
//    
//    // 初始化滤波器: 采样率1kHz, 截止频率100Hz
//    IIR_LowPass_Init(&lpf, 1000.0f, 100.0f);
//    
//    // 模拟输入信号处理
//    float input_signal[10] = {0.1f, 0.5f, 0.2f, -0.3f, 0.4f, 0.1f, -0.2f, 0.3f, -0.1f, 0.0f};
//    float output_signal[10];
//    
//    for (int i = 0; i < 10; i++) {
//        output_signal[i] = IIR_Filter_Update(&lpf, input_signal[i]);
//    }
//    
//    return 0;
//}