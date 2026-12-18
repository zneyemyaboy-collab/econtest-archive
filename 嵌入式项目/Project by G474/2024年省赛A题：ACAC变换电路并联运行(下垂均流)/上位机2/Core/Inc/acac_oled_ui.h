#ifndef __ACAC_OLED_UI_H__
#define __ACAC_OLED_UI_H__

#include <stdint.h>

#define ACAC_OLED_WIDTH_PIXELS          128U
#define ACAC_OLED_HEIGHT_PIXELS         64U
#define ACAC_OLED_FONT_WIDTH_PIXELS     6U
#define ACAC_OLED_FONT_HEIGHT_PIXELS    8U
#define ACAC_OLED_MAX_CHARS             (ACAC_OLED_WIDTH_PIXELS / ACAC_OLED_FONT_WIDTH_PIXELS)
#define ACAC_OLED_REFRESH_MS            100U

#define ACAC_OLED_LINE_Y(line)          ((uint8_t)((line) * ACAC_OLED_FONT_HEIGHT_PIXELS))

#if defined(__CC_ARM)
#define ACAC_OLED_INLINE static __inline
#else
#define ACAC_OLED_INLINE static inline
#endif

ACAC_OLED_INLINE uint8_t ACAC_OLED_LineFits(const char *line)
{
    uint8_t length = 0U;

    if (line == 0) {
        return 0U;
    }

    while (*line != '\0') {
        if (length >= ACAC_OLED_MAX_CHARS) {
            return 0U;
        }
        length++;
        line++;
    }

    return 1U;
}

#endif
