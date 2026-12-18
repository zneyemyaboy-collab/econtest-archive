#include <stdint.h>
#include <stdbool.h>
#include <math.h>

bool current_12b(const uint16_t *zero, uint16_t ref, float amp,
                 uint16_t raw, float min_span, float *result)
{
    if (!zero || !result || !isfinite(amp) || amp == 0.0f) return false;
    if (!isfinite(min_span) || min_span < 1.0f) return false;
    if (!ref || ref >= 4095 || !raw || raw >= 4095) return false;
    uint32_t sum = 0;
    for (unsigned i = 0; i < 256; ++i) {
        if (!zero[i] || zero[i] >= 4095) return false;
        sum += zero[i];
    }
    float offset = sum / 256.0f;
    float span = (float)ref - offset;
    if (fabsf(span) < min_span) return false;
    float value = ((float)raw - offset) * amp / span;
    if (!isfinite(value)) return false;
    *result = value;
    return true;
}
