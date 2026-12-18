/* STM32G474 功率级的硬件逐周期过流保护。
 *
 * 保护链路（除一根飞线外全部位于片内）：
 *   相电流采样（飞线；在本板上取自 Ib 节点 / PE9） -> PE7（COMP4 同相输入，IO2）
 *   COMP4 反相输入                 -> DAC3_CH2（内部阈值，无外部引脚）
 *   COMP4 输出                     -> HRTIM FLT2（内部连接，COMP4 硬连线至 FLT2）
 *   HRTIM FLT2 -> 全部 6 个定时器 FaultEnable=FAULT2，输出 FaultLevel=INACTIVE
 *                 => MOSFET 在 <100 ns 内被强制关断，全程无需 CPU 参与。
 *
 * 随后软件锁存 g_power_fault（在 20 kHz 控制中断中轮询），使跳闸
 * 一直保持到复位为止，而不是每个 PWM 周期自动恢复。
 *
 * 注意：单个 COMP 只能捕获正向过流。负方向以及
 * 另外两相由 main.c 中的软件逐拍双极性跳闸保护覆盖。
 */
#ifndef __PROTECT_HW_H
#define __PROTECT_HW_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32g4xx_hal.h"

/* 每相瞬时值硬件跳闸电流（峰值，单位 A）。务必按你的硬件额定值设置。 */
#define HW_OCP_TRIP_A         7.0f

/* 由 main.c 标定得到的电流采样传递关系：
 *   Vadc = HW_OCP_VMID + I * HW_OCP_VOLT_PER_AMP   （信号以 1.65 V 为中点） */
#define HW_OCP_VMID           1.65f
#define HW_OCP_VOLT_PER_AMP   0.2035f
#define HW_OCP_VREF           3.3f

void    HW_OCP_Init(void);                  /* 配置 COMP4 + DAC3_CH2 + HRTIM FLT2，然后使能 */
void    HW_OCP_SetTripCurrent(float amps);  /* 运行时重新计算并装载 DAC3 阈值 */
uint8_t HW_OCP_Tripped(void);               /* HRTIM FLT2 已触发则返回 1 */

#ifdef __cplusplus
}
#endif

#endif /* __PROTECT_HW_H */
