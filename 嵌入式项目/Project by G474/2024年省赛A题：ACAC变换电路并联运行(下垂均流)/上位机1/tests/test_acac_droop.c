#include <math.h>
#include <stdio.h>

#include "../Core/Inc/acac_droop.h"

static int nearly_equal(float a, float b)
{
    return fabsf(a - b) < 0.0001f;
}

int main(void)
{
    float ref_light = ACAC_DroopVoltageRef(24.0f, 0.5f, 1.0f, 0.0f, 40.0f);
    float ref_heavy = ACAC_DroopVoltageRef(24.0f, 0.5f, 4.0f, 0.0f, 40.0f);
    float ref_negative_current = ACAC_DroopVoltageRef(24.0f, 0.5f, -4.0f, 0.0f, 40.0f);
    float duty_low = ACAC_DroopNextDuty(0.02f, -0.5f);
    float duty_high = ACAC_DroopNextDuty(0.98f, 0.5f);

    if (!nearly_equal(ref_light, 23.5f)) {
        printf("ref_light expected 23.5, got %.6f\n", ref_light);
        return 1;
    }

    if (!nearly_equal(ref_heavy, 22.0f)) {
        printf("ref_heavy expected 22.0, got %.6f\n", ref_heavy);
        return 1;
    }

    if (!nearly_equal(ref_negative_current, ref_heavy)) {
        printf("negative current should use rms magnitude, got %.6f\n", ref_negative_current);
        return 1;
    }

    if (!nearly_equal(duty_low, ACAC_DUTY_MIN)) {
        printf("duty_low expected %.6f, got %.6f\n", ACAC_DUTY_MIN, duty_low);
        return 1;
    }

    if (!nearly_equal(duty_high, ACAC_DUTY_MAX)) {
        printf("duty_high expected %.6f, got %.6f\n", ACAC_DUTY_MAX, duty_high);
        return 1;
    }

    puts("acac droop tests passed");
    return 0;
}
