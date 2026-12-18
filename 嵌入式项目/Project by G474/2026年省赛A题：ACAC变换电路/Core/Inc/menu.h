#ifndef __MENU_H
#define __MENU_H

#ifdef __cplusplus
extern "C" {
#endif

#include "sys.h"
#include "arm_math.h"

/*
 * 128×160 竖屏仪表界面。整流和逆变为常用页，故障锁存后显示摘要和详情。
 * 主循环调用 Menu_Poll，按键与功率状态仍由 main.c 管理。
 * 同页按 10Hz 更新变化的字符，翻页与故障切换立即刷新。
 */
#define MENU_PAGE_COUNT   2U

/* 功率级锁存故障来源：由控制层写入，菜单用于显示具体原因。 */
typedef enum
{
    POWER_FAULT_NONE = 0,
    POWER_FAULT_SW_OCP,
    POWER_FAULT_UDC_OVP,
    POWER_FAULT_ADC_DMA,
    POWER_FAULT_ADC_WATCHDOG,
    POWER_FAULT_HW_OCP,
    POWER_FAULT_INV_UDC_UV,
    POWER_FAULT_INV_LINE_OV,
    POWER_FAULT_INV_FB,
    POWER_FAULT_INV_SAT,
    POWER_FAULT_INV_PWM,
    POWER_FAULT_IS_RAIL,     /* 电流采样贴轨 */
    POWER_FAULT_UDC_FB       /* 母线采样贴轨或电压未跟随基准 */
} PowerFaultCode;

/* 同一故障码下的明确子原因；故障页直接显示这些原因，不再让数值承担含义。 */
typedef enum
{
    POWER_DETAIL_NONE = 0,
    POWER_DETAIL_INV_OV_AB,
    POWER_DETAIL_INV_OV_BC,
    POWER_DETAIL_INV_OV_CA,
    POWER_DETAIL_ADC4_RAIL,
    POWER_DETAIL_ADC5_RAIL,
    POWER_DETAIL_INV_FB_MAG_LOSS,
    POWER_DETAIL_INV_FB_POLARITY,
    POWER_DETAIL_INV_FB_NOT_ARMED,
    POWER_DETAIL_INV_FB_MULTIPLE,
    POWER_DETAIL_INV_SAT_QPR,
    POWER_DETAIL_INV_SAT_VECTOR,
    POWER_DETAIL_INV_SAT_BOTH,
    POWER_DETAIL_INV_PWM_NAN,
    POWER_DETAIL_INV_PWM_RANGE,
    POWER_DETAIL_INV_PWM_PATTERN,
    POWER_DETAIL_UDC_ADC_RAIL,
    POWER_DETAIL_UDC_TRACK_LOSS
} PowerFaultDetailCode;

/*
 * 封波前快照：仅在故障发生的一拍写入一次，LCD在主循环中低速读取。
 * ISR内不执行snprintf/LCD/SPI，因此完整诊断不会增加正常控制拍的显示负担。
 */
typedef struct
{
    uint8_t valid;
    uint8_t detail;
    uint8_t acdc_on;
    uint8_t inv_on;
    uint8_t inv_closed_loop;
    uint8_t inv_fb_ok;
    uint8_t inv_fb_fault;
    uint8_t inv_dpwm_active;
    uint16_t confirm_count;
    uint16_t pfc_sat_count;
    uint32_t tick_ms;
    uint32_t adc_frame;

    float32_t fault_value;
    float32_t fault_limit;
    float32_t udc;
    float32_t udc_ctrl;
    float32_t udc_ff;
    float32_t udc_target;
    float32_t us;
    float32_t is;
    float32_t is_target;
    float32_t acdc_pwm_m;
    float32_t udc_ref_soft;
    float32_t ip_cmd;
    float32_t pf;
    float32_t adapt_factor;
    float32_t udc_kp;
    float32_t udc_ki;
    float32_t uab;
    float32_t ubc;
    float32_t uca;
    float32_t fout_hz;
    float32_t fb_mag;
    float32_t ref_mag;
    float32_t dot_a;
    float32_t dot_b;
    float32_t corr_a;
    float32_t corr_b;
    float32_t corr_raw_a;
    float32_t corr_raw_b;
    float32_t qpr_corr_limit;
    float32_t cmd_mag;
    float32_t cmd_limit;
    float32_t pwm_a;
    float32_t pwm_b;
    float32_t pwm_c;
    uint16_t adc1_raw;
    uint16_t adc2_raw;
    uint16_t adc2_offset;
    uint16_t adc3_raw;
    uint16_t adc4_raw;
    uint16_t adc5_raw;
} PowerFaultSnapshot;

void Menu_Poll(uint16_t page);

/*
 * 一次性操作提示：显示在常用页底部，到时恢复按键提示。
 * 用于"按键被联锁拒绝"这类不产生故障锁存、但必须让操作者知道原因的场景。
 * 仅在主循环上下文调用（与 Menu_Poll 同线程）；格式化在这里完成，main.c 不必引入 stdio。
 */
void Menu_Noticef(uint32_t hold_ms, const char *fmt, ...);

#ifdef __cplusplus
}
#endif

#endif
