#ifndef METER_CHANNEL_H
#define METER_CHANNEL_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/*
 * 通用仪表级采样发布模块
 *
 * 设计目标：
 * 1. 原始ADC/控制量仍可在高频中断中实时更新；
 * 2. 本模块按固定采样点数形成测量窗口；
 * 3. 支持RMS、平均值、绝对值平均三种计算方式；
 * 4. 支持窗口结果的一阶平滑与显示死区；
 * 5. 不依赖HAL、不使用动态内存，适合在ADC/DMA中断中调用；
 * 6. 使用发布序列保证主循环读取到同一批完整结果。
 */

typedef enum
{
    METER_MODE_RMS = 0,       /* sqrt(sum(x^2) / N)，适合交流电压、电流 */
    METER_MODE_MEAN,          /* sum(x) / N，适合直流量 */
    METER_MODE_ABS_MEAN       /* sum(abs(x)) / N */
} MeterMode;

typedef enum
{
    METER_STATUS_OK = 0,
    METER_STATUS_NULL,
    METER_STATUS_BAD_WINDOW,
    METER_STATUS_BAD_ALPHA,
    METER_STATUS_BAD_DEADBAND,
    METER_STATUS_BAD_MODE
} MeterStatus;

/* 主循环读取的稳定快照。 */
typedef struct
{
    float raw_value;          /* 当前窗口直接计算结果 */
    float filtered_value;     /* 一阶滤波后的结果 */
    float display_value;      /* 带死区保持的显示结果 */
    uint32_t update_count;    /* 已完成窗口数量 */
    uint8_t display_changed;  /* 本窗口是否改变显示值 */
} MeterSnapshot;

/* 每个测量通道对应一个MeterChannel实例。 */
typedef struct
{
    /* 配置参数 */
    MeterMode mode;
    uint32_t window_samples;
    float filter_alpha;
    float display_deadband;

    /* 窗口内部状态，仅由采样任务/中断写入 */
    float accumulator;
    uint32_t sample_count;
    volatile uint8_t result_valid;

    /* 发布区：publish_sequence为偶数时数据稳定，发布过程中为奇数。 */
    volatile uint32_t publish_sequence;
    volatile float raw_value;
    volatile float filtered_value;
    volatile float display_value;
    volatile uint32_t update_count;
    volatile uint8_t display_changed;
} MeterChannel;

/*
 * 初始化或重新配置通道。
 *
 * window_samples：一个仪表更新窗口内的采样点数，必须大于0。
 * filter_alpha：0 < alpha <= 1；1表示不做额外一阶滤波。
 * display_deadband：显示死区，必须大于等于0。
 *
 * 调用后会清空原有累加值和历史结果。
 */
MeterStatus MeterChannel_Init(MeterChannel *channel,
                              MeterMode mode,
                              uint32_t window_samples,
                              float filter_alpha,
                              float display_deadband);

/* 清空累加器和已发布结果，但保留当前配置。 */
void MeterChannel_Reset(MeterChannel *channel);

/*
 * 输入一个新样本。
 * 返回1：本次样本使窗口结算并发布了新结果；
 * 返回0：窗口尚未结束，或channel为空。
 */
uint8_t MeterChannel_PushSample(MeterChannel *channel, float sample);

/* 读取一个一致的结果快照。 */
uint8_t MeterChannel_ReadSnapshot(const MeterChannel *channel,
                                  MeterSnapshot *snapshot);

/* 快速读取当前仪表显示值。 */
float MeterChannel_GetDisplayValue(const MeterChannel *channel);

/* 快速读取最近一个窗口的直接计算值。 */
float MeterChannel_GetRawValue(const MeterChannel *channel);

/* 判断是否至少已经完成过一个测量窗口。 */
uint8_t MeterChannel_IsValid(const MeterChannel *channel);

#ifdef __cplusplus
}
#endif

#endif /* METER_CHANNEL_H */
