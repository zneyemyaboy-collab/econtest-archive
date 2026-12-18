#include "auto_tune.h"

// 全局自动调参数据
static AutoTuneData tune_data;

/**
 * @brief 初始化自动调参模块
 * @param amplitude 继电器幅度
 * @param setpoint 目标值
 * @param timeout 超时时间(ms)
 */
void auto_tune_init(float amplitude, float setpoint, uint32_t timeout)
{
    // 初始化调参数据
    tune_data.state = TUNE_STATE_IDLE;
    tune_data.relay_amplitude = amplitude;
    tune_data.setpoint = setpoint;
    tune_data.last_error = 0.0f;
    tune_data.cycle_count = 0;
    tune_data.max_cycles = 5;
    tune_data.peak_count = 0;
    tune_data.Ku = 0.0f;
    tune_data.Pu = 0.0f;
    tune_data.Kp = 0.0f;
    tune_data.Ki = 0.0f;
    tune_data.Kd = 0.0f;
    tune_data.start_time = HAL_GetTick();
    tune_data.timeout = timeout;
    tune_data.direction = 1;
}

/**
 * @brief 启动自动调参
 */
void auto_tune_start(void)
{
    tune_data.state = TUNE_STATE_START;
    tune_data.peak_count = 0;
    tune_data.cycle_count = 0;
    tune_data.start_time = HAL_GetTick();
}

/**
 * @brief 自动调参主函数
 * @param feedback 当前反馈值
 * @param output 输出值(通过指针返回)
 * @return 调参状态
 */
TuneState auto_tune_process(float feedback, float *output)
{
    float error = tune_data.setpoint - feedback;
    uint32_t current_time = HAL_GetTick();
    
    // 检查超时
    if (current_time - tune_data.start_time > tune_data.timeout) {
        tune_data.state = TUNE_STATE_IDLE;
        return TUNE_STATE_IDLE;
    }
    
    // 每隔1秒输出一次PID参数
    if (current_time - tune_data.last_output_time >= 1000) {
        switch (tune_data.state) {
            case TUNE_STATE_IDLE:
                printf("Tune state: IDLE\n");
                break;
            case TUNE_STATE_START:
                printf("Tune state: START\n");
                break;
            case TUNE_STATE_RELAY_TEST:
                printf("Tune state: RELAY_TEST, Feedback: %.3f, Output: %.3f\n", feedback, *output);
                break;
            case TUNE_STATE_ANALYZE:
                printf("Tune state: ANALYZE\n");
                break;
            case TUNE_STATE_CALCULATE:
                printf("Tune state: CALCULATE, Ku: %.4f, Pu: %.4f\n", tune_data.Ku, tune_data.Pu);
                break;
            case TUNE_STATE_VALIDATE:
                printf("Tune state: VALIDATE, Kp: %.4f, Ki: %.4f, Kd: %.4f\n", tune_data.Kp, tune_data.Ki, tune_data.Kd);
                break;
            case TUNE_STATE_COMPLETE:
                printf("Tune state: COMPLETE, Final Kp: %.4f, Ki: %.4f, Kd: %.4f\n", tune_data.Kp, tune_data.Ki, tune_data.Kd);
                break;
        }
        tune_data.last_output_time = current_time;
    }
    
    switch (tune_data.state) {
        case TUNE_STATE_IDLE:
            *output = 0.0f;
            break;
            
        case TUNE_STATE_START:
            // 初始化状态
            tune_data.last_error = error;
            tune_data.direction = (error > 0) ? 1 : -1;
            *output = tune_data.direction * tune_data.relay_amplitude;
            tune_data.state = TUNE_STATE_RELAY_TEST;
            break;
            
        case TUNE_STATE_RELAY_TEST:
            // 继电器测试
            // 修改后
		if ((tune_data.last_error * error < 0) || (fabs(error) > 1.0f)) {
                // 记录峰值
                if (tune_data.peak_count < MAX_PEAKS) {
                    tune_data.peak_values[tune_data.peak_count] = feedback;
                    tune_data.peak_times[tune_data.peak_count] = current_time;
                    tune_data.peak_count++;
                }
                
                // 切换继电器方向
                tune_data.direction *= -1;
                *output = tune_data.direction * tune_data.relay_amplitude;
                
                // 检查是否收集了足够的峰值
                if (tune_data.peak_count >= 4) {
                    tune_data.state = TUNE_STATE_ANALYZE;
                }
            }
            tune_data.last_error = error;
            break;
            
        case TUNE_STATE_ANALYZE:
            // 分析数据
            if (tune_data.peak_count >= 4) {
                // 计算临界周期 Pu
                uint32_t period1 = tune_data.peak_times[3] - tune_data.peak_times[1];
                uint32_t period2 = tune_data.peak_times[2] - tune_data.peak_times[0];
                tune_data.Pu = (period1 + period2) / 2.0f / 1000.0f; // 转换为秒
                
                // 计算临界增益 Ku
                float amplitude1 = fabs(tune_data.peak_values[1] - tune_data.peak_values[0]);
                float amplitude2 = fabs(tune_data.peak_values[3] - tune_data.peak_values[2]);
                float avg_amplitude = (amplitude1 + amplitude2) / 2.0f;
                tune_data.Ku = 4.0f * tune_data.relay_amplitude / (3.1415926f * avg_amplitude);
                
                tune_data.state = TUNE_STATE_CALCULATE;
            } else {
                tune_data.state = TUNE_STATE_IDLE;
            }
            *output = 0.0f;
            break;
            
        case TUNE_STATE_CALCULATE:
            // 计算PID参数 (Ziegler-Nichols方法)
            // 对于电流环，推荐使用PI控制器
            tune_data.Kp = 0.45f * tune_data.Ku;
            tune_data.Ki = 2.0f * tune_data.Kp / tune_data.Pu;
            tune_data.Kd = 0.0f; // 电流环一般不需要微分
            
            tune_data.state = TUNE_STATE_VALIDATE;
            *output = 0.0f;
            break;
            
        case TUNE_STATE_VALIDATE:
            // 验证参数
            // 这里可以添加验证逻辑，例如阶跃响应测试
            tune_data.state = TUNE_STATE_COMPLETE;
            *output = 0.0f;
            break;
            
        case TUNE_STATE_COMPLETE:
            // 调参完成
            *output = 0.0f;
            break;
    }
    
    return tune_data.state;
}
/**
 * @brief 获取调参结果
 * @param Kp 比例系数
 * @param Ki 积分系数
 * @param Kd 微分系数
 * @return 是否成功获取参数
 */
bool auto_tune_get_result(float *Kp, float *Ki, float *Kd)
{
    if (tune_data.state == TUNE_STATE_COMPLETE) {
        *Kp = tune_data.Kp;
        *Ki = tune_data.Ki;
        *Kd = tune_data.Kd;
        return true;
    }
    return false;
}

/**
 * @brief 获取临界参数
 * @param Ku 临界增益
 * @param Pu 临界周期
 * @return 是否成功获取参数
 */
bool auto_tune_get_critical(float *Ku, float *Pu)
{
    if (tune_data.state >= TUNE_STATE_CALCULATE) {
        *Ku = tune_data.Ku;
        *Pu = tune_data.Pu;
        return true;
    }
    return false;
}

/**
 * @brief 应用调参结果到PID控制器
 * @param pid PID控制器指针
 */
void auto_tune_apply_result(PID_CONTROLLER *pid)
{
    if (tune_data.state == TUNE_STATE_COMPLETE) {
        pid->kp = tune_data.Kp;
        pid->ki = tune_data.Ki;
        pid->kd = tune_data.Kd;
    }
}