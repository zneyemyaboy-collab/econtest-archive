#include <stdio.h>

#include "../Core/Inc/acac_oled_ui.h"

static int expect_fit(const char *line)
{
    if (!ACAC_OLED_LineFits(line)) {
        printf("line should fit OLED width: %s\n", line);
        return 1;
    }
    return 0;
}

int main(void)
{
    if (ACAC_OLED_LINE_Y(0) != 0U) {
        puts("line 0 y coordinate mismatch");
        return 1;
    }

    if (ACAC_OLED_LINE_Y(7) != 56U) {
        puts("line 7 y coordinate mismatch");
        return 1;
    }

    if (expect_fit("Us: 24.0 Uc: 23.8")) {
        return 1;
    }

    if (expect_fit("I1: 1.23 I2: 1.20")) {
        return 1;
    }

    if (expect_fit("Set: 24.0 Rv:0.50")) {
        return 1;
    }

    if (ACAC_OLED_LineFits("this line is intentionally too wide for a 128x64 oled")) {
        puts("overwide line should not fit");
        return 1;
    }

    puts("acac oled ui tests passed");
    return 0;
}
