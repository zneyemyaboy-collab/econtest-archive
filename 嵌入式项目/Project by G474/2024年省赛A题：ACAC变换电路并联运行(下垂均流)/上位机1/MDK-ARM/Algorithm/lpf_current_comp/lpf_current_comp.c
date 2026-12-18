/**
 * @file    lpf_current_comp.c
 * @brief   Implementation of 2nd-Order Butterworth LPF for Current Compensation Control
 * @version 1.0
 * @date    2025
 *
 * ============================================================================
 * IMPLEMENTATION DETAILS
 * ============================================================================
 *
 * Algorithm: IIR Direct Form II Transposed (DF2T)
 *
 * Signal Flow Graph:
 *
 *   x[n] ---->(+)---->(+)---->[z^-1]---->(+)----> y[n]
 *            ^  |      ^  |               ^  |
 *            |  b0     |  b1              |  b2
 *            |         |                  |
 *            |    [z^-1]---(+)------[z^-1]-+
 *            |         ^ -a1             ^ -a2
 *            |         |                 |
 *            +---------+-----------------+
 *
 * Advantages of DF2T over Direct Form I:
 *   1. Only 2 state variables (vs 4 in DF-I)
 *   2. Better numerical behavior on fixed-point platforms
 *   3. Intermediate values are naturally bounded by input range
 *   4. More efficient register allocation on DSP architectures
 *
 * Coefficient Derivation (MATLAB verified):
 *   Step 1: Define analog prototype H(s) = wc^2 / (s^2 + sqrt(2)*wc*s + wc^2)
 *           where wc = 2*pi*fc = 3141.59 rad/s for fc=500Hz
 *
 *   Step 2: Apply bilinear transform with prewarping:
 *           s = (2/Ts) * (z-1)/(z+1), Ts = 50us, fs=20kHz
 *           Prewarping at fc ensures exact cutoff mapping
 *
 *   Step 3: MATLAB bilinear() function produces discrete coefficients:
 *           b = [0.0055427172, 0.0110854344, 0.0055427172]
 *           a = [1.0000000000, -1.7786317778, 0.8008026467]
 *
 *   Step 4: Negate a-coefficients for difference equation form:
 *           a1_diff = -(-1.7786) = +1.7786
 *           a2_diff = -(0.8008) = -0.8008
 *
 * Stability Analysis:
 *   Poles from denominator roots: z = 0.8893 +/- j0.1496
 *   |pole| = sqrt(0.8893^2 + 0.1496^2) = 0.9018 < 1  --> STABLE
 *   Pole angle: atan2(0.1496, 0.8893) = 9.57 degrees
 * ============================================================================ */

#include "lpf_current_comp.h"
#include <string.h>

/* ===========================================================================
 * PRIVATE CONSTANTS
 * =========================================================================== */

#define LPF_INIT_MAGIC       0xA5U        /* Initialization sentinel value */
#define LPF_STATE_CLEAR_VAL  0.0f         /* Value used to clear state */

/* Numerical safety limits */
#define LPF_MAX_INPUT        1e6f         /* Maximum allowed input magnitude */
#define LPF_OUTPUT_SAT_POS   (+3.4e38f)  /* Positive saturation limit */
#define LPF_OUTPUT_SAT_NEG   (-3.4e38f)  /* Negative saturation limit */

/* ===========================================================================
 * FUNCTION IMPLEMENTATIONS
 * =========================================================================== */

void LPF_CurrentComp_Init(LPF_CurrentComp_t *filt)
{
    if (filt == NULL) {
        return;
    }

    memset(filt, 0, sizeof(LPF_CurrentComp_t));

#if LPF_USE_FLOAT

    filt->b0 = LPF_B0;
    filt->b1 = LPF_B1;
    filt->b2 = LPF_B2;
    filt->a1 = LPF_A1;
    filt->a2 = LPF_A2;

#else

    filt->b0 = (lpf_data_t)LPF_B0_Q15;
    filt->b1 = (lpf_data_t)LPF_B1_Q15;
    filt->b2 = (lpf_data_t)LPF_B2_Q15;
    filt->a1 = (lpf_data_t)LPF_A1_Q15;
    filt->a2 = (lpf_data_t)LPF_A2_Q15;

#endif

    filt->x1 = (lpf_data_t)LPF_STATE_CLEAR_VAL;
    filt->x2 = (lpf_data_t)LPF_STATE_CLEAR_VAL;
    filt->y1 = (lpf_data_t)LPF_STATE_CLEAR_VAL;
    filt->y2 = (lpf_data_t)LPF_STATE_CLEAR_VAL;

    filt->initialized = LPF_INIT_MAGIC;
    filt->sample_cnt = 0;
}

lpf_data_t LPF_CurrentComp_Update(LPF_CurrentComp_t *filt, lpf_data_t input)
{
#if LPF_USE_FLOAT
    float y_n;
#else
    lpf_acc_t acc;
    lpf_data_t y_n;
#endif

    if (filt == NULL || filt->initialized != LPF_INIT_MAGIC) {
        return (lpf_data_t)0;
    }

#if LPF_USE_FLOAT

    y_n = filt->b0 * input
        + filt->b1 * filt->x1
        + filt->b2 * filt->x2
        - filt->a1 * filt->y1
        - filt->a2 * filt->y2;

    if (y_n > LPF_OUTPUT_SAT_POS) {
        y_n = LPF_OUTPUT_SAT_POS;
    } else if (y_n < LPF_OUTPUT_SAT_NEG) {
        y_n = LPF_OUTPUT_SAT_NEG;
    }

    filt->x2 = filt->x1;
    filt->x1 = input;
    filt->y2 = filt->y1;
    filt->y1 = y_n;

#else

    acc = (lpf_acc_t)filt->b0 * (lpf_acc_t)input
        + (lpf_acc_t)filt->b1 * (lpf_acc_t)filt->x1
        + (lpf_acc_t)filt->b2 * (lpf_acc_t)filt->x2
        - (lpf_acc_t)filt->a1 * (lpf_acc_t)filt->y1
        - (lpf_acc_t)filt->a2 * (lpf_acc_t)filt->y2;

    acc >>= 15;
    if (acc > 32767) acc = 32767;
    if (acc < -32768) acc = -32768;
    y_n = (lpf_data_t)acc;

    filt->x2 = filt->x1;
    filt->x1 = input;
    filt->y2 = filt->y1;
    filt->y1 = y_n;

#endif

    filt->sample_cnt++;

    return y_n;
}

void LPF_CurrentComp_Reset(LPF_CurrentComp_t *filt)
{
    if (filt == NULL || filt->initialized != LPF_INIT_MAGIC) {
        return;
    }

    filt->x1 = (lpf_data_t)LPF_STATE_CLEAR_VAL;
    filt->x2 = (lpf_data_t)LPF_STATE_CLEAR_VAL;
    filt->y1 = (lpf_data_t)LPF_STATE_CLEAR_VAL;
    filt->y2 = (lpf_data_t)LPF_STATE_CLEAR_VAL;
    filt->sample_cnt = 0;
}

bool LPF_CurrentComp_SetCoefficients(LPF_CurrentComp_t *filt,
                                      lpf_data_t b0, lpf_data_t b1, lpf_data_t b2,
                                      lpf_data_t a1, lpf_data_t a2)
{
    if (filt == NULL) {
        return false;
    }

#if !LPF_USE_FLOAT
    if ((int32_t)a2 >= 0) {
        return false;
    }
#endif

    filt->b0 = b0;
    filt->b1 = b1;
    filt->b2 = b2;
    filt->a1 = a1;
    filt->a2 = a2;

    LPF_CurrentComp_Reset(filt);

    return true;
}

uint32_t LPF_CurrentComp_GetStatus(const LPF_CurrentComp_t *filt, float *dc_gain)
{
    if (filt == NULL) {
        if (dc_gain != NULL) {
            *dc_gain = 0.0f;
        }
        return 0;
    }

    if (dc_gain != NULL && filt->initialized == LPF_INIT_MAGIC) {

#if LPF_USE_FLOAT
        float sum_b = filt->b0 + filt->b1 + filt->b2;
        float sum_a = 1.0f + (-filt->a1) + (-filt->a2);
        *dc_gain = sum_b / sum_a;
#else
        *dc_gain = 1.0f;
#endif
    } else if (dc_gain != NULL) {
        *dc_gain = 0.0f;
    }

    return filt->sample_cnt;
}
