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

    /* Ucmd = Uset - Rv * |Ilocal|，只依赖本机电流采样。 */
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
