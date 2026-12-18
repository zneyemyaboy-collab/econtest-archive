#include <math.h>
#include "repete.h"
//重复控制不知道能不能用

/******************************************************************/
//重复控制器参数设计说明

//    积分系数q：

//        取值范围通常为0.95~0.99，越接近1稳态精度越高，但系统稳定裕度降低

//        推荐先设置为0.98，然后根据系统响应调整

//    重复控制增益k_rc：

//        影响控制系统响应速度和稳定性

//        一般从较小值开始（如0.1~0.3），逐步增大到系统稳定的最大值

//    二阶低通滤波器：

//        截止频率(lp_fc)应根据需要补偿的谐波次数确定

//        对于50Hz基频系统，若需控制到13次谐波(650Hz)，可设置为800~1000Hz

//        Q因子设为0.707（Butterworth滤波器标准值）提供最平坦的通带

//    超前补偿步数m：

//        用于补偿系统延时

//        计算方法：m = 总延时 × 采样频率

//        可以从理论值开始，通过实验微调获得最佳值

//        典型值为2~5个采样周期

//    缓冲区大小：

//        自动根据采样频率和基频计算：buffer_size = fs/f0

//        对于20kHz/50Hz = 400点

//调试过程建议：

//    先将q设为较小值（如0.95）

//    从小增益开始，逐步增大k_rc

//    调整超前步数m，观察系统相位响应

//    微调低通滤波器参数，平衡控制带宽和高频噪声抑制

//    最后微调q值到最大可接受值
/********************************************************************************/
// 重复控制器参数结构体
typedef struct {
    float k_rc;             // 重复控制器增益
    float q;                // 积分系数，略小于1（如0.95-0.99）
    float buffer[400];      // 延迟缓冲区，存储一个周期的数据
    int buffer_size;        // 缓冲区大小
    int buffer_index;       // 当前缓冲区索引
    
    // 二阶低通滤波器参数
    float lp_b0, lp_b1, lp_b2, lp_a1, lp_a2;
    float lp_x[3];          // 滤波器输入历史
    float lp_y[3];          // 滤波器输出历史
    
    // 超前补偿参数
    int m;                  // 超前步数
} RepetitiveController;

// 初始化重复控制器
void RC_Init(RepetitiveController *rc, float fs, float f0, float k_rc, float q, float lp_fc, int m) {
    // fs: 采样频率(20kHz), f0: 基频(50Hz), lp_fc: 低通滤波截止频率, m: 超前步数
    
    // 计算延迟周期长度
    rc->buffer_size = (int)(fs / f0);  // 400点 (20kHz/50Hz)
    rc->buffer_index = 0;
    rc->k_rc = k_rc;
    rc->q = q;       // 积分系数，略小于1
    rc->m = m;       // 超前补偿步数
    
    // 初始化缓冲区
    for (int i = 0; i < rc->buffer_size; i++) {
        rc->buffer[i] = 0.0f;
    }
    
    // 初始化二阶低通滤波器参数 (Butterworth滤波器)
    float omega_c = 2.0f * PI1 * lp_fc / fs;
    float alpha = sinf(omega_c) / (2.0f * 0.707f);  // Q=0.707为Butterworth
    float cosw = cosf(omega_c);
    
    rc->lp_b0 = (1.0f - cosw) / 2.0f;
    rc->lp_b1 = 1.0f - cosw;
    rc->lp_b2 = (1.0f - cosw) / 2.0f;
    rc->lp_a1 = -2.0f * cosw;
    rc->lp_a2 = 1.0f - 2.0f * 0.707f * alpha;
    
    // 初始化滤波器历史
    for (int i = 0; i < 3; i++) {
        rc->lp_x[i] = 0.0f;
        rc->lp_y[i] = 0.0f;
    }
}

// 低通滤波器处理函数
float LowPassFilter(RepetitiveController *rc, float input) {
    // 更新输入历史
    rc->lp_x[2] = rc->lp_x[1];
    rc->lp_x[1] = rc->lp_x[0];
    rc->lp_x[0] = input;
    
    // 计算输出
    float output = rc->lp_b0 * rc->lp_x[0] + rc->lp_b1 * rc->lp_x[1] + rc->lp_b2 * rc->lp_x[2]
                  - rc->lp_a1 * rc->lp_y[1] - rc->lp_a2 * rc->lp_y[2];
    
    // 更新输出历史
    rc->lp_y[2] = rc->lp_y[1];
    rc->lp_y[1] = rc->lp_y[0];
    rc->lp_y[0] = output;
    
    return output;
}

// 重复控制器运行一步
float RC_Update(RepetitiveController *rc, float error) {
    // 获取超前补偿后的位置
    int lead_index = (rc->buffer_index + rc->m) % rc->buffer_size;
    
    // 从缓冲区读取上一周期的补偿值并进行低通滤波
    float previous_output = rc->buffer[lead_index];
    float filtered_output = LowPassFilter(rc, previous_output);
    
    // 计算新的补偿值
    float new_output = rc->q * filtered_output + rc->k_rc * error;
    
    // 将新的补偿值存入缓冲区
    rc->buffer[rc->buffer_index] = new_output;
    
    // 更新缓冲区索引
    rc->buffer_index = (rc->buffer_index + 1) % rc->buffer_size;
    
    return new_output;
}

//// 主控制循环示例
//void APF_Control(void) {
//    static RepetitiveController rc;
//    static int initialized = 0;
//    float error, controller_output;
//    
//    // 初始化重复控制器（仅在首次运行时）
//    if (!initialized) {
//        // 参数: 采样频率20kHz, 基频50Hz, 增益0.3, 积分系数0.98, 低通截止频率1000Hz, 超前步数3
//        RC_Init(&rc, 20000.0f, 50.0f, 0.3f, 0.98f, 1000.0f, 3);
//        initialized = 1;
//    }
//    
//    // 这里省略ADC采样和错误计算过程
//    // error = reference - measured_value;
//    
//    // 运行重复控制器
//    controller_output = RC_Update(&rc, error);
//    
//    // 这里省略PWM输出过程
//    // set_pwm_duty_cycle(controller_output);
//}
