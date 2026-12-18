#include "menu.h"
#include "lcd.h"
#include "inv.h"
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

/* 只读主循环和控制中断发布的显示数据。 */
extern float32_t Us_meter, Is_meter, Udc_meter, PF_meas;
extern volatile float32_t g_inv_uab_mean_sq, g_inv_ubc_mean_sq, g_inv_uca_mean_sq;
extern volatile uint8_t g_inv_rms_valid;
extern volatile float32_t Udc_target, Vll_target;
extern volatile uint16_t AC_DC_State, DC_AC_State;
extern volatile uint8_t g_power_fault;
extern volatile PowerFaultCode g_power_fault_code;
extern volatile PowerFaultSnapshot g_power_fault_snapshot;
extern volatile uint8_t g_fault_detail_page;
extern InvController INV;

#define MENU_PERIOD_MS 100U
#define FIELD_MAX_COLS 20U
#define FIELD_CACHE_SIZE 26U
#define LARGE_DIGIT 30U
#define WIDE_TRAIL 0xFFFFU

#define RGB565(r, g, b) ((uint16_t)((((r) & 0xF8U) << 8) | (((g) & 0xFCU) << 3) | ((b) >> 3)))
#define UI_BG      RGB565(8U, 18U, 32U)
#define UI_PANEL   RGB565(17U, 34U, 54U)
#define UI_CHIP    RGB565(25U, 48U, 73U)
#define UI_KEY     RGB565(17U, 62U, 77U)
#define UI_RULE    RGB565(43U, 68U, 93U)
#define UI_MINT    RGB565(81U, 231U, 190U)
#define UI_SKY     RGB565(111U, 201U, 255U)
#define UI_VIOLET  RGB565(200U, 171U, 255U)
#define UI_MUTED   RGB565(188U, 208U, 229U)
#define UI_TEXT    RGB565(236U, 246U, 255U)
#define UI_AMBER   RGB565(255U, 209U, 121U)
#define UI_TRIP    RGB565(255U, 132U, 154U)
#define UI_TRIP_BG RGB565(62U, 32U, 54U)

typedef struct
{
    uint16_t cells[FIELD_MAX_COLS];
    uint16_t color;
} MenuFieldCache;

#include "menu_glyphs.h"

static MenuFieldCache fields[FIELD_CACHE_SIZE];
static uint8_t next_field;
static uint8_t bar_widths[3];
static char notice_text[64];
static uint32_t notice_start_ms;
static uint32_t notice_duration_ms;

/* 屏上文字只使用 ASCII 和 BMP 汉字。无效字节和不支持的字符用问号替代。 */
static uint16_t next_glyph(const char **cursor)
{
    const uint8_t *p = (const uint8_t *)*cursor;
    uint16_t code = p[0];
    if (code == 0U) {return ' ';}
    *cursor += 1;
    if ((code >= 32U) && (code <= 126U)) {return code;}
    if ((code >= 0xE0U) && (code <= 0xEFU) &&
        ((p[1] & 0xC0U) == 0x80U) && ((p[2] & 0xC0U) == 0x80U))
    {
        *cursor += 2;
        return (uint16_t)(((code & 0x0FU) << 12) | ((p[1] & 0x3FU) << 6) | (p[2] & 0x3FU));
    }
    return '?';
}

/* 字模为 2 位灰度，每四像素一字节。RGB565 混色后整块送屏。 */
static uint16_t blend(uint16_t bg, uint16_t fg, uint16_t weight)
{
    uint16_t r = (uint16_t)((((bg >> 11) * (3U - weight)) + ((fg >> 11) * weight) + 1U) / 3U);
    uint16_t g = (uint16_t)(((((bg >> 5) & 63U) * (3U - weight)) + (((fg >> 5) & 63U) * weight) + 1U) / 3U);
    uint16_t b = (uint16_t)((((bg & 31U) * (3U - weight)) + ((fg & 31U) * weight) + 1U) / 3U);
    return (uint16_t)((r << 11) | (g << 5) | b);
}

static void draw_bitmap(uint16_t x, uint16_t y, uint8_t width, uint8_t height,
                        uint16_t fg, uint16_t bg, const uint8_t *bitmap)
{
    uint16_t palette[4] = {bg, blend(bg, fg, 1U), blend(bg, fg, 2U), fg};
    uint16_t pixel;
    LCD_Address_Set(x, y, x + width - 1U, y + height - 1U);
    for (pixel = 0U; pixel < (uint16_t)(width * height); ++pixel)
    {
        LCD_WR_DATA(palette[(bitmap[pixel >> 2] >> (2U * (pixel & 3U))) & 3U]);
    }
}

static void draw_glyph(uint16_t x, uint16_t y, uint8_t size, uint16_t code,
                       uint16_t fg, uint16_t bg)
{
    if (size == LARGE_DIGIT)
    {
        if ((code >= '0') && (code <= '9'))
        {
            draw_bitmap(x, y, 15, size, fg, bg, menu_digits[code - '0']);
        }
        else if ((code == '.') || (code == '-'))
        {
            draw_bitmap(x, y, 15, size, fg, bg, menu_digits[(code == '.') ? 10U : 11U]);
        }
        else {LCD_Fill(x, y, x + 15U, y + size, bg);}
        return;
    }
    if (code <= 126U)
    {
        const uint8_t *bitmap;
        if (size == 14U) {bitmap = menu_latin14[code - ' '];}
        else if (size == 16U) {bitmap = menu_latin16[code - ' '];}
        else {bitmap = menu_latin12[code - ' '];}
        draw_bitmap(x, y, size / 2U, size, fg, bg, bitmap);
        return;
    }

    {
        uint16_t i;
        uint16_t count = MENU_HAN12_COUNT;
        const uint16_t *codes = menu_han12_codes;
        const uint8_t *bitmaps = &menu_han12[0][0];
        if (size == 14U)
        {
            count = MENU_HAN14_COUNT;
            codes = menu_han14_codes;
            bitmaps = &menu_han14[0][0];
        }
        else if (size == 16U)
        {
            count = MENU_HAN16_COUNT;
            codes = menu_han16_codes;
            bitmaps = &menu_han16[0][0];
        }
        for (i = 0U; i < count; ++i)
        {
            if (codes[i] == code)
            {
                draw_bitmap(x, y, size, size, fg, bg, bitmaps + i * (size * size / 4U));
                return;
            }
        }
    }
    LCD_Fill(x, y, x + size, y + size, bg);
    draw_glyph(x, y, size, '?', fg, bg);
}

/* 字段坐标在单页内固定。一个汉字占两个半宽格，变化时覆盖对应像素。 */
static void field(uint16_t x, uint16_t y, uint8_t size, uint8_t cols,
                  uint16_t fg, uint16_t bg, const char *text)
{
    MenuFieldCache *cache = &fields[next_field++];
    uint8_t col = 0U;
    while (col < cols)
    {
        uint16_t ch = next_glyph(&text);
        uint8_t wide = ch > 126U;
        if (wide && ((col + 1U) == cols))
        {
            ch = ' ';
            wide = 0U;
        }
        if (((cache->cells[col] != ch) || (cache->color != fg)) &&
            ((ch != ' ') || ((cache->cells[col] != ' ') && (cache->cells[col] != 0U))))
        {
            draw_glyph(x + col * (size / 2U), y, size, ch, fg, bg);
        }
        cache->cells[col++] = ch;
        if (wide) {cache->cells[col++] = WIDE_TRAIL;}
    }
    cache->color = fg;
}

void Menu_Noticef(uint32_t hold_ms, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    (void)vsnprintf(notice_text, sizeof(notice_text), fmt, ap);
    va_end(ap);
    notice_start_ms = HAL_GetTick();
    notice_duration_ms = hold_ms;
}

static void draw_icon(uint16_t page)
{
    uint16_t color = (page >= 0x100U) ? UI_TRIP : ((page == 0U) ? UI_MINT : UI_SKY);
    LCD_Fill(6, 5, 26, 24, (page >= 0x100U) ? UI_TRIP_BG : UI_CHIP);
    if (page >= 0x100U)
    {
        LCD_Fill(15, 8, 17, 16, color);
        LCD_Fill(15, 18, 17, 21, color);
    }
    else if (page == 0U)
    {
        LCD_DrawLine(9, 15, 12, 10, color);
        LCD_DrawLine(12, 10, 16, 18, color);
        LCD_DrawLine(16, 18, 19, 13, color);
        LCD_Fill(20, 13, 24, 15, color);
    }
    else
    {
        LCD_Fill(10, 16, 13, 20, UI_MINT);
        LCD_Fill(14, 12, 17, 20, UI_SKY);
        LCD_Fill(18, 8, 21, 20, UI_VIOLET);
    }
}

/* 深色底、桥级状态条和测量面板仅在切页时重绘。 */
static void draw_layout(uint16_t page)
{
    uint8_t i;
    LCD_Fill(0, 0, LCD_W, LCD_H, UI_BG);
    draw_icon(page);
    LCD_Fill(6, 27, 122, 28, UI_RULE);
    LCD_Fill(6, 132, 122, 133, UI_RULE);
    if (page < 2U)
    {
        LCD_Fill(6, 30, 60, 46, UI_CHIP);
        LCD_Fill(68, 30, 122, 46, UI_CHIP);
    }
    if ((page == 0U) || (page == 0x100U))
    {
        LCD_Fill(6, 50, 122, 98, page == 0U ? UI_PANEL : UI_TRIP_BG);
        LCD_Fill(6, 50, 8, 98, page == 0U ? UI_MINT : UI_TRIP);
        for (i = 0U; i < 3U; ++i)
        {
            uint16_t x = 6U + i * 40U;
            LCD_Fill(x, 102, x + 36U, 130, UI_PANEL);
        }
    }
    if (page == 1U) {LCD_Fill(6, 50, 122, 105, UI_PANEL);}
    if (page == 0x101U)
    {
        for (i = 0U; i < 6U; ++i)
        {
            uint16_t y = 47U + i * 14U;
            LCD_Fill(6, y, 122, y + 13U, (i & 1U) ? UI_BG : UI_PANEL);
        }
    }
    if (page == 0U)
    {
        LCD_Fill(6, 134, 42, 148, UI_KEY);
        LCD_Fill(46, 134, 82, 148, UI_CHIP);
        LCD_Fill(86, 134, 122, 148, UI_CHIP);
    }
    else
    {
        LCD_Fill(6, 134, 62, 148, page == 1U ? UI_KEY : UI_TRIP_BG);
        LCD_Fill(66, 134, 122, 148, UI_CHIP);
    }
    (void)memset(fields, 0, sizeof(fields));
    (void)memset(bar_widths, 0xFF, sizeof(bar_widths));
}

static void header(const char *title, const char *index, uint16_t color)
{
    field(31, 6, 16, 8, UI_TEXT, UI_BG, title);
    field(102, 8, 12, 3, color, UI_BG, index);
}

static void stage_status(uint8_t rect_on, uint8_t inv_on)
{
    field(9, 32, 12, 8, rect_on ? UI_MINT : UI_MUTED, UI_CHIP,
          rect_on ? "整流运行" : "整流停止");
    field(61, 32, 12, 1, (rect_on && inv_on) ? UI_MINT : UI_MUTED, UI_BG, ">");
    field(71, 32, 12, 8, inv_on ? UI_SKY : UI_MUTED, UI_CHIP,
          inv_on ? "逆变运行" : "逆变停止");
}

static void tile(uint16_t x, uint16_t y, uint16_t bg, const char *label,
                 const char *value, uint16_t color)
{
    field(x, y, 12, 5, UI_MUTED, bg, label);
    field(x, y + 13U, 12, 5, color, bg, value);
}

static void number(char *text, size_t capacity, const char *format, float32_t value)
{
    int len = snprintf(text, capacity, format, value);
    if ((len < 0) || ((size_t)len >= capacity) || !isfinite(value)) {(void)strcpy(text, "--");}
}

static void hint(const char *fallback)
{
    uint8_t active = ((HAL_GetTick() - notice_start_ms) < notice_duration_ms);
    if (!active) {notice_duration_ms = 0U;}
    field(6, 148, 12, 19, active ? UI_AMBER : UI_MUTED, UI_BG, active ? notice_text : fallback);
}

static void page_rectifier(void)
{
    uint8_t rect_on = (AC_DC_State != 0U);
    uint8_t inv_on = (DC_AC_State != 0U);
    char bus[6], setpoint[25], voltage[6], current[6], pf[6];

    header("整流监测", "1/2", UI_MINT);
    stage_status(rect_on, inv_on);
    number(bus, sizeof(bus), "%.1f", Udc_meter);
    (void)snprintf(setpoint, sizeof(setpoint), "目标 %.1f", Udc_target);
    field(12, 52, 12, 8, UI_MUTED, UI_PANEL, "母线电压");
    field(64, 52, 12, 9, UI_MUTED, UI_PANEL, setpoint);
    field(10, 65, LARGE_DIGIT, 5, UI_TEXT, UI_PANEL, bus);
    field(89, 76, 16, 1, UI_MINT, UI_PANEL, "V");

    number(voltage, sizeof(voltage), "%.1f", Us_meter);
    number(current, sizeof(current), "%.2f", Is_meter);
    number(pf, sizeof(pf), "%.2f", PF_meas);
    tile(9, 103, UI_PANEL, "输入V", voltage, UI_TEXT);
    tile(49, 103, UI_PANEL, "输入A", current, UI_TEXT);
    tile(89, 103, UI_PANEL, "功因", pf, UI_TEXT);
    field(7, 134, 14, 5, UI_MINT, UI_KEY, rect_on ? "4停止" : "3启动");
    field(47, 134, 14, 5, UI_TEXT, UI_CHIP, "2逆变");
    field(87, 134, 14, 5, UI_TEXT, UI_CHIP, "5全停");
    hint("");
}

/* 线电压条按目标电压的 1.2 倍满量程绘制，刻度标出目标。 */
static void phase_row(uint8_t index, const char *label, uint16_t color,
                      float32_t rms, float32_t target, uint8_t valid)
{
    uint16_t y = 65U + index * 13U;
    uint8_t width = 0U;
    char value[6] = "--";
    if (valid)
    {
        number(value, sizeof(value), "%.1f", rms);
        if ((target > 0.0f) && (rms >= 0.0f) && isfinite(rms))
        {
            width = (uint8_t)fminf(48.0f, (rms / target) * 40.0f + 0.5f);
        }
    }
    field(12, y, 12, 2, color, UI_PANEL, label);
    field(88, y, 12, 5, UI_TEXT, UI_PANEL, value);
    if (bar_widths[index] != width)
    {
        LCD_Fill(33, y + 4U, 81, y + 9U, UI_RULE);
        if (width != 0U) {LCD_Fill(33, y + 4U, 33U + width, y + 9U, color);}
        LCD_Fill(72, y + 3U, 73, y + 10U, UI_TEXT);
        bar_widths[index] = width;
    }
}

static void page_inverter(void)
{
    uint8_t rect_on = (AC_DC_State != 0U);
    uint8_t inv_on = (DC_AC_State != 0U);
    uint8_t closed = INV.closed_loop_en;
    uint8_t valid = g_inv_rms_valid;
    float32_t target = Vll_target;
    float32_t ab = 0.0f, bc = 0.0f, ca = 0.0f;
    const char *loop = closed ? "闭环" : "开环";
    uint16_t loop_color = UI_TEXT;
    char bus[6], frequency[6], setpoint[25];

    header("逆变监测", "2/2", UI_SKY);
    stage_status(rect_on, inv_on);
    (void)snprintf(setpoint, sizeof(setpoint), "目标 %.1f", target);
    field(12, 51, 12, 8, UI_MUTED, UI_PANEL, "线电压V");
    field(64, 51, 12, 9, UI_MUTED, UI_PANEL, setpoint);
    if (valid)
    {
        ab = sqrtf(fmaxf(0.0f, g_inv_uab_mean_sq));
        bc = sqrtf(fmaxf(0.0f, g_inv_ubc_mean_sq));
        ca = sqrtf(fmaxf(0.0f, g_inv_uca_mean_sq));
    }
    phase_row(0, "AB", UI_MINT, ab, target, valid);
    phase_row(1, "BC", UI_SKY, bc, target, valid);
    phase_row(2, "CA", UI_VIOLET, ca, target, valid);
    if (closed && inv_on && (INV.fb_ok == 0U))
    {
        loop = INV.fb_fault ? "异常" : "等待";
        loop_color = UI_AMBER;
    }
    number(bus, sizeof(bus), "%.1fV", Udc_meter);
    number(frequency, sizeof(frequency), "%.0fHz", INV.fout_hz);
    tile(9, 106, UI_BG, "母线", bus, UI_TEXT);
    tile(49, 106, UI_BG, "设定", frequency, UI_TEXT);
    tile(89, 106, UI_BG, "环路", loop, loop_color);
    field(10, 134, 14, 7, UI_SKY, UI_KEY, !inv_on ? "1 启动" : (closed ? "1 开环" : "1 闭环"));
    field(70, 134, 14, 7, UI_TEXT, UI_CHIP, "2 整流");
    hint((rect_on || inv_on) ? "全停 先按2再按5" : "");
}

static const char *fault_cause(PowerFaultCode code, uint8_t detail)
{
    switch (code)
    {
        case POWER_FAULT_SW_OCP:       return "交流输入过流";
        case POWER_FAULT_UDC_OVP:      return "母线过压";
        case POWER_FAULT_ADC_DMA:      return "采样传输故障";
        case POWER_FAULT_ADC_WATCHDOG: return "采样超时";
        case POWER_FAULT_HW_OCP:       return "硬件过流";
        case POWER_FAULT_IS_RAIL:      return "电流采样贴轨";
        case POWER_FAULT_UDC_FB:       return (detail == POWER_DETAIL_UDC_ADC_RAIL) ?
                                              "母线采样贴轨" : "母线未跟踪";
        case POWER_FAULT_INV_UDC_UV:   return "逆变母线欠压";
        case POWER_FAULT_INV_LINE_OV:
            if (detail == POWER_DETAIL_INV_OV_AB) {return "AB线电压超限";}
            if (detail == POWER_DETAIL_INV_OV_BC) {return "BC线电压超限";}
            if (detail == POWER_DETAIL_INV_OV_CA) {return "CA线电压超限";}
            return "逆变线电压超限";
        case POWER_FAULT_INV_FB:
            if (detail == POWER_DETAIL_ADC4_RAIL) {return "ADC4采样贴轨";}
            if (detail == POWER_DETAIL_ADC5_RAIL) {return "ADC5采样贴轨";}
            if (detail == POWER_DETAIL_INV_FB_MAG_LOSS) {return "反馈幅值丢失";}
            if (detail == POWER_DETAIL_INV_FB_POLARITY) {return "反馈极性异常";}
            if (detail == POWER_DETAIL_INV_FB_NOT_ARMED) {return "反馈未就绪";}
            return "逆变反馈异常";
        case POWER_FAULT_INV_SAT:
            if (detail == POWER_DETAIL_INV_SAT_QPR) {return "校正电压超限";}
            if (detail == POWER_DETAIL_INV_SAT_VECTOR) {return "调制指令超限";}
            if (detail == POWER_DETAIL_INV_SAT_BOTH) {return "校正及调制超限";}
            return "逆变控制饱和";
        case POWER_FAULT_INV_PWM:
            if (detail == POWER_DETAIL_INV_PWM_NAN) {return "占空比无效";}
            if (detail == POWER_DETAIL_INV_PWM_RANGE) {return "占空比超限";}
            return "钳位状态异常";
        default: return "未知故障";
    }
}

static const char *fault_measurement(PowerFaultCode code, uint8_t detail)
{
    switch (code)
    {
        case POWER_FAULT_SW_OCP:       return "电流峰值A";
        case POWER_FAULT_UDC_OVP:
        case POWER_FAULT_INV_UDC_UV:   return "母线电压V";
        case POWER_FAULT_INV_LINE_OV:  return "线电压峰值V";
        case POWER_FAULT_ADC_DMA:      return "故障掩码";
        case POWER_FAULT_ADC_WATCHDOG: return "间隔ms";
        case POWER_FAULT_HW_OCP:       return "保护设定A";
        case POWER_FAULT_IS_RAIL:      return "ADC2原码";
        case POWER_FAULT_UDC_FB:       return (detail == POWER_DETAIL_UDC_ADC_RAIL) ?
                                              "ADC3原码" : "电压偏差V";
        case POWER_FAULT_INV_FB:
            if (detail == POWER_DETAIL_ADC4_RAIL) {return "ADC4原码";}
            if (detail == POWER_DETAIL_ADC5_RAIL) {return "ADC5原码";}
            return "故障掩码";
        case POWER_FAULT_INV_SAT:      return "指令电压V";
        case POWER_FAULT_INV_PWM:      return "占空比";
        default: return "触发值";
    }
}

static void fault_summary(PowerFaultCode code, const volatile PowerFaultSnapshot *s)
{
    float32_t value = s->fault_value;
    float32_t limit = s->fault_limit;
    const char *label = fault_measurement(code, s->detail);
    const char *format = (code == POWER_FAULT_SW_OCP) ? "%.2f" : "%.1f";
    char measured[6], limit_text[6], bus[6];

    if ((code == POWER_FAULT_INV_SAT) && (s->detail == POWER_DETAIL_INV_SAT_QPR))
    {
        label = "校正电压V";
        value = fmaxf(fabsf(s->corr_raw_a), fabsf(s->corr_raw_b));
        limit = s->qpr_corr_limit;
    }
    else if (code == POWER_FAULT_INV_SAT)
    {
        value = s->cmd_mag;
        limit = s->cmd_limit;
    }
    if ((code == POWER_FAULT_ADC_DMA) || (code == POWER_FAULT_ADC_WATCHDOG) ||
        (code == POWER_FAULT_IS_RAIL) || (code == POWER_FAULT_INV_FB) ||
        ((code == POWER_FAULT_UDC_FB) && (s->detail == POWER_DETAIL_UDC_ADC_RAIL)))
    {
        format = "%.0f";
    }
    if (code == POWER_FAULT_HW_OCP)
    {
        value = limit;
        limit = 0.0f;
    }
    if (code == POWER_FAULT_INV_PWM) {format = "%.3f";}
    number(measured, sizeof(measured), format, value);
    number(limit_text, sizeof(limit_text), format, limit);
    if ((code == POWER_FAULT_INV_PWM) && (s->detail == POWER_DETAIL_INV_PWM_NAN))
    {
        (void)strcpy(measured, "--");
    }
    number(bus, sizeof(bus), "%.1fV", s->udc);
    field(12, 52, 12, 16, UI_MUTED, UI_TRIP_BG, label);
    field(10, 65, LARGE_DIGIT, 5, UI_TRIP, UI_TRIP_BG, measured);
    field(89, 66, 12, 5, UI_MUTED, UI_TRIP_BG, (limit > 0.0f) ? "门限" : "");
    field(89, 80, 12, 5, UI_TEXT, UI_TRIP_BG, (limit > 0.0f) ? limit_text : "");
    tile(9, 103, UI_PANEL, "母线", bus, UI_TEXT);
    tile(49, 103, UI_PANEL, "整流", s->acdc_on ? "运行" : "停止", UI_TEXT);
    tile(89, 103, UI_PANEL, "逆变", s->inv_on ? "运行" : "停止", UI_TEXT);
}

static void detail_row(uint8_t row, const char *label, const char *value)
{
    uint16_t y = 47U + row * 14U;
    uint16_t bg = (row & 1U) ? UI_BG : UI_PANEL;
    field(9, y, 12, 6, UI_MUTED, bg, label);
    field(48, y, 12, 12, UI_TEXT, bg, value);
}

static void fault_details(PowerFaultCode code, const volatile PowerFaultSnapshot *s)
{
    char text[40];
    if ((code >= POWER_FAULT_INV_UDC_UV) && (code <= POWER_FAULT_INV_PWM))
    {
        (void)snprintf(text, sizeof(text), "%.1f/%.1f", s->uab, s->ubc);
        detail_row(0, "AB/BC", text);
        (void)snprintf(text, sizeof(text), "%.1fV", s->uca);
        detail_row(1, "CA", text);
        (void)snprintf(text, sizeof(text), "%.1f/%.1f", s->cmd_mag, s->cmd_limit);
        detail_row(2, "令/限", text);
        (void)snprintf(text, sizeof(text), "%u/%u", (unsigned)s->adc4_raw, (unsigned)s->adc5_raw);
        detail_row(3, "ADC4/5", text);
    }
    else
    {
        (void)snprintf(text, sizeof(text), "%.2f/%.2f", s->is, s->is_target);
        detail_row(0, "实/参A", text);
        (void)snprintf(text, sizeof(text), "%.2f/%.2f", s->ip_cmd, s->acdc_pwm_m);
        detail_row(1, "指令/M", text);
        (void)snprintf(text, sizeof(text), "%u/%u", (unsigned)s->adc1_raw, (unsigned)s->adc2_raw);
        detail_row(2, "ADC1/2", text);
        (void)snprintf(text, sizeof(text), "%u/%u", (unsigned)s->adc3_raw, (unsigned)s->adc2_offset);
        detail_row(3, "3/偏置", text);
    }
    (void)snprintf(text, sizeof(text), "%.1f/%.1f", s->udc, s->udc_ctrl);
    detail_row(4, "母线V", text);
    (void)snprintf(text, sizeof(text), "%lu", (unsigned long)s->adc_frame);
    detail_row(5, "帧号", text);
}

static void page_fault(uint8_t details)
{
    PowerFaultCode code = g_power_fault_code;
    const volatile PowerFaultSnapshot *snapshot = &g_power_fault_snapshot;
    uint8_t reset_required = (code == POWER_FAULT_ADC_DMA) ||
                             (code == POWER_FAULT_ADC_WATCHDOG) ||
                             (code == POWER_FAULT_HW_OCP);
    header(details ? "故障详情" : "保护动作", details ? "2/2" : "1/2", UI_TRIP);
    field(8, 30, 14, 16, UI_TRIP, UI_BG, fault_cause(code, snapshot->detail));
    if (details) {fault_details(code, snapshot);}
    else {fault_summary(code, snapshot);}

    field(10, 134, 14, 7, UI_TRIP, UI_TRIP_BG, details ? "2 摘要" : "2 详情");
    field(70, 134, 14, 7, UI_TEXT, UI_CHIP, reset_required ? "请复位" : "5 清除");
    field(6, 148, 12, 19, reset_required ? UI_AMBER : UI_MUTED, UI_BG,
          reset_required ? "需复位控制器" : (details ? "" : "状态取自跳闸瞬间"));
}

void Menu_Poll(uint16_t page)
{
    static uint16_t last_page = 0xFFFFU;
    static uint32_t last_ms;
    uint32_t now = HAL_GetTick();
    uint8_t fault = (g_power_fault != 0U) && (g_power_fault_snapshot.valid != 0U);
    uint8_t details = (uint8_t)(g_fault_detail_page & 1U);

    page = fault ? (0x100U + details) : (page % MENU_PAGE_COUNT);
    if (page != last_page)
    {
        draw_layout(page);
        last_page = page;
    }
    else if ((now - last_ms) < MENU_PERIOD_MS) {return;}
    last_ms = now;

    next_field = 0U;
    if (fault) {page_fault(details);}
    else if (page == 0U) {page_rectifier();}
    else {page_inverter();}
}
