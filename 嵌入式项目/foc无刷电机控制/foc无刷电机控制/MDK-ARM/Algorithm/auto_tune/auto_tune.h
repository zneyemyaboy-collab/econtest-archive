#ifndef __AUTO_TUNE_H__
#define __AUTO_TUNE_H__

#include "main.h"
#include "stm32g4xx_hal.h"
#include <stdbool.h>

// 峰值数据最大数量
#define MAX_PEAKS 10

// 自动调参状态
typedef enum {
    TUNE_STATE_IDLE,
    TUNE_STATE_START,
    TUNE_STATE_RELAY_TEST,
    TUNE_STATE_ANALYZE,
    TUNE_STATE_CALCULATE,
    TUNE_STATE_VALIDATE,
    TUNE_STATE_COMPLETE
} TuneState;

// 自动调参数据结构
typedef struct {
    TuneState state;              // 当前调参状态
    float relay_amplitude;        // 继电器幅度
    float setpoint;               // 目标值
    float last_error;             // 上次误差
    uint32_t cycle_count;         // 周期计数
    uint32_t max_cycles;          // 最大周期数
    float peak_values[MAX_PEAKS]; // 峰值数据
    uint32_t peak_times[MAX_PEAKS];  // 峰值时间
    uint32_t peak_count;          // 峰值计数
    float Ku;                     // 临界增益
    float Pu;                     // 临界周期
    float Kp;                     // 计算出的Kp
    float Ki;                     // 计算出的Ki
    float Kd;                     // 计算出的Kd
    uint32_t start_time;          // 开始时间
    uint32_t last_output_time;    // 上次输出时间
    uint32_t timeout;             // 超时时间
    int direction;                // 继电器方向
} AutoTuneData;

/**
 * @brief 初始化自动调参模块
 * @param amplitude 继电器幅度
 * @param setpoint 目标值
 * @param timeout 超时时间(ms)
 */
void auto_tune_init(float amplitude, float setpoint, uint32_t timeout);

/**
 * @brief 启动自动调参
 */
void auto_tune_start(void);

/**
 * @brief 自动调参主函数
 * @param feedback 当前反馈值
 * @param output 输出值(通过指针返回)
 * @return 调参状态
 */
TuneState auto_tune_process(float feedback, float *output);

/**
 * @brief 获取调参结果
 * @param Kp 比例系数
 * @param Ki 积分系数
 * @param Kd 微分系数
 * @return 是否成功获取参数
 */
bool auto_tune_get_result(float *Kp, float *Ki, float *Kd);

/**
 * @brief 获取临界参数
 * @param Ku 临界增益
 * @param Pu 临界周期
 * @return 是否成功获取参数
 */
bool auto_tune_get_critical(float *Ku, float *Pu);

/**
 * @brief 应用调参结果到PID控制器
 * @param pid PID控制器指针
 */
void auto_tune_apply_result(PID_CONTROLLER *pid);

#endif // __AUTO_TUNE_H__ 	