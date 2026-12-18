#include "meter_channel.h"

#include <math.h>
#include <stddef.h>

static uint8_t MeterChannel_ModeValid(MeterMode mode)
{
    return ((mode == METER_MODE_RMS) ||
            (mode == METER_MODE_MEAN) ||
            (mode == METER_MODE_ABS_MEAN)) ? 1U : 0U;
}

static float MeterChannel_CalculateWindow(const MeterChannel *channel)
{
    float mean_value;

    mean_value = channel->accumulator / (float)channel->window_samples;

    if (channel->mode == METER_MODE_RMS)
    {
        /* 防止极小负数因浮点舍入进入sqrtf。 */
        if (mean_value < 0.0f)
        {
            mean_value = 0.0f;
        }

        return sqrtf(mean_value);
    }

    return mean_value;
}

static void MeterChannel_Publish(MeterChannel *channel,
                                 float raw_value,
                                 float filtered_value,
                                 float display_value,
                                 uint8_t display_changed)
{
    /* 简单序列锁：写入前为奇数，写入完成后为偶数。 */
    channel->publish_sequence++;

    channel->raw_value = raw_value;
    channel->filtered_value = filtered_value;
    channel->display_value = display_value;
    channel->display_changed = display_changed;
    channel->update_count++;

    channel->publish_sequence++;
}

MeterStatus MeterChannel_Init(MeterChannel *channel,
                              MeterMode mode,
                              uint32_t window_samples,
                              float filter_alpha,
                              float display_deadband)
{
    if (channel == NULL)
    {
        return METER_STATUS_NULL;
    }

    if (MeterChannel_ModeValid(mode) == 0U)
    {
        return METER_STATUS_BAD_MODE;
    }

    if (window_samples == 0U)
    {
        return METER_STATUS_BAD_WINDOW;
    }

    if ((filter_alpha <= 0.0f) || (filter_alpha > 1.0f))
    {
        return METER_STATUS_BAD_ALPHA;
    }

    if (display_deadband < 0.0f)
    {
        return METER_STATUS_BAD_DEADBAND;
    }

    channel->mode = mode;
    channel->window_samples = window_samples;
    channel->filter_alpha = filter_alpha;
    channel->display_deadband = display_deadband;

    MeterChannel_Reset(channel);

    return METER_STATUS_OK;
}

void MeterChannel_Reset(MeterChannel *channel)
{
    if (channel == NULL)
    {
        return;
    }

    channel->accumulator = 0.0f;
    channel->sample_count = 0U;
    channel->result_valid = 0U;

    channel->publish_sequence = 0U;
    channel->raw_value = 0.0f;
    channel->filtered_value = 0.0f;
    channel->display_value = 0.0f;
    channel->update_count = 0U;
    channel->display_changed = 0U;
}

uint8_t MeterChannel_PushSample(MeterChannel *channel, float sample)
{
    float raw_value;
    float filtered_value;
    float display_value;
    uint8_t display_changed;

    if (channel == NULL)
    {
        return 0U;
    }

    switch (channel->mode)
    {
        case METER_MODE_RMS:
            channel->accumulator += sample * sample;
            break;

        case METER_MODE_MEAN:
            channel->accumulator += sample;
            break;

        case METER_MODE_ABS_MEAN:
            channel->accumulator += fabsf(sample);
            break;

        default:
            return 0U;
    }

    channel->sample_count++;

    if (channel->sample_count < channel->window_samples)
    {
        return 0U;
    }

    raw_value = MeterChannel_CalculateWindow(channel);

    if (channel->result_valid == 0U)
    {
        /* 第一帧直接发布，避免从0开始缓慢爬升。 */
        filtered_value = raw_value;
        display_value = raw_value;
        display_changed = 1U;
        channel->result_valid = 1U;
    }
    else
    {
        filtered_value =
            channel->filtered_value +
            channel->filter_alpha *
            (raw_value - channel->filtered_value);

        if (fabsf(filtered_value - channel->display_value) >=
            channel->display_deadband)
        {
            display_value = filtered_value;
            display_changed = 1U;
        }
        else
        {
            display_value = channel->display_value;
            display_changed = 0U;
        }
    }

    MeterChannel_Publish(channel,
                         raw_value,
                         filtered_value,
                         display_value,
                         display_changed);

    channel->accumulator = 0.0f;
    channel->sample_count = 0U;

    return 1U;
}

uint8_t MeterChannel_ReadSnapshot(const MeterChannel *channel,
                                  MeterSnapshot *snapshot)
{
    uint32_t sequence_begin;
    uint32_t sequence_end;

    if ((channel == NULL) || (snapshot == NULL))
    {
        return 0U;
    }

    for (;;)
    {
        sequence_begin = channel->publish_sequence;

        if ((sequence_begin & 1U) != 0U)
        {
            continue;
        }

        snapshot->raw_value = channel->raw_value;
        snapshot->filtered_value = channel->filtered_value;
        snapshot->display_value = channel->display_value;
        snapshot->update_count = channel->update_count;
        snapshot->display_changed = channel->display_changed;

        sequence_end = channel->publish_sequence;

        if ((sequence_begin == sequence_end) &&
            ((sequence_end & 1U) == 0U))
        {
            break;
        }
    }

    return 1U;
}

float MeterChannel_GetDisplayValue(const MeterChannel *channel)
{
    MeterSnapshot snapshot;

    if (MeterChannel_ReadSnapshot(channel, &snapshot) == 0U)
    {
        return 0.0f;
    }

    return snapshot.display_value;
}

float MeterChannel_GetRawValue(const MeterChannel *channel)
{
    MeterSnapshot snapshot;

    if (MeterChannel_ReadSnapshot(channel, &snapshot) == 0U)
    {
        return 0.0f;
    }

    return snapshot.raw_value;
}

uint8_t MeterChannel_IsValid(const MeterChannel *channel)
{
    if (channel == NULL)
    {
        return 0U;
    }

    return channel->result_valid;
}
