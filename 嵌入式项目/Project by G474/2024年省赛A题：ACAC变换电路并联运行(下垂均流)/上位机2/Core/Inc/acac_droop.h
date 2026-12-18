#ifndef __ACAC_DROOP_H__
#define __ACAC_DROOP_H__

#ifdef __cplusplus
extern "C" {
#endif

#if defined(__CC_ARM)
#define ACAC_DROOP_INLINE static __inline
#else
#define ACAC_DROOP_INLINE static inline
#endif

#define ACAC_DUTY_MIN                     0.01f
#define ACAC_DUTY_MAX                     0.99f
#define ACAC_DROOP_REF_MIN                0.0f
#define ACAC_DROOP_REF_MAX                40.0f
#define ACAC_DROOP_DEFAULT_VIRTUAL_R      0.50f
#define ACAC_CURRENT_RATIO_MIN             0.50f
#define ACAC_CURRENT_RATIO_MAX             1.10f
#define ACAC_CURRENT_RATIO_DEFAULT         1.00f
#define ACAC_CURRENT_RATIO_STEP            0.05f

ACAC_DROOP_INLINE float ACAC_DroopAbs(float value)
{
    return (value < 0.0f) ? -value : value;
}

ACAC_DROOP_INLINE float ACAC_DroopClamp(float value, float lower, float upper)
{
    float temp;

    if (lower > upper) {
        temp = lower;
        lower = upper;
        upper = temp;
    }

    if (value < lower) {
        return lower;
    }

    if (value > upper) {
        return upper;
    }

    return value;
}

ACAC_DROOP_INLINE float ACAC_DroopBranch2VirtualResistance(float branch1_virtual_resistance,
                                                            float current_ratio)
{
    if (branch1_virtual_resistance < 0.0f) {
        branch1_virtual_resistance = 0.0f;
    }

    current_ratio = ACAC_DroopClamp(current_ratio,
                                    ACAC_CURRENT_RATIO_MIN,
                                    ACAC_CURRENT_RATIO_MAX);

    /* I1 / I2 is approximately Rv2 / Rv1. */
    return branch1_virtual_resistance * current_ratio;
}

ACAC_DROOP_INLINE float ACAC_DroopVoltageRef(float voltage_base,
                                             float virtual_resistance,
                                             float current_rms,
                                             float ref_min,
                                             float ref_max)
{
    float local_current = ACAC_DroopAbs(current_rms);

    if (virtual_resistance < 0.0f) {
        virtual_resistance = 0.0f;
    }

    return ACAC_DroopClamp(voltage_base - virtual_resistance * local_current,
                           ref_min,
                           ref_max);
}

ACAC_DROOP_INLINE float ACAC_DroopNextDuty(float duty, float delta)
{
    return ACAC_DroopClamp(duty + delta, ACAC_DUTY_MIN, ACAC_DUTY_MAX);
}

#ifdef __cplusplus
}
#endif

#endif
