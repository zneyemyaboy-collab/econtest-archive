#include <stdint.h>
#include <stdbool.h>

bool tim_check(uint32_t clk, uint32_t hz, uint16_t psc,
               uint32_t div, uint32_t ns, uint16_t *arr, uint8_t *dtg)
{
    if (!clk || !hz || !arr || !dtg) return false;
    if (div != 1 && div != 2 && div != 4) return false;
    uint64_t den = 2ULL * (psc + 1U) * hz;
    if (clk % den != 0) return false;
    uint64_t top = clk / den;
    uint64_t base = 1000000000ULL * div;
    uint64_t prod = (uint64_t)clk * ns;
    uint64_t ticks = prod / base + (prod % base != 0);
    if (top < 2 || top > 65535 || ticks == 0 || ticks > 127) return false;
    if (ticks * div >= top * (psc + 1U)) return false;
    *arr = (uint16_t)top;
    *dtg = (uint8_t)ticks;
    return true;
}
