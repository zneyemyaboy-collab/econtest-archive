#ifndef __PHASE_TABLE_H__
#define __PHASE_TABLE_H__

#include <stdint.h>
#include "main.h"
#include "arm_math.h"

/*============================================================================
 * 三角函数查表模块
 * 提供sin/cos查表功能，避免实时计算开销
 *============================================================================*/

#define TRIG_TYPE_SIN      0
#define TRIG_TYPE_COS      1

/*============================================================================
 * 初始化函数
 * @param table:    存储三角函数值的数组指针
 * @param size:     数组大小（点数）
 * @param type:     TRIG_TYPE_SIN 或 TRIG_TYPE_COS
 *============================================================================*/
void TrigTable_Init(float* table, uint16_t size, uint8_t type);

/*============================================================================
 * 查表函数
 * @param table:    三角函数表指针
 * @param size:     数组大小（点数）
 * @param theta:    弧度值 (0 ~ 2*PI)
 * @return:         对应的三角函数值
 *============================================================================*/
float Trig_Lookup(const float* table, uint16_t size, float theta);

/*============================================================================
 * 便捷宏定义 - 简化调用
 *============================================================================*/
#define SIN_LOOKUP(table, size, theta)  Trig_Lookup(table, size, theta)
#define COS_LOOKUP(table, size, theta)  Trig_Lookup(table, size, theta)

/*============================================================================
 * 带相位偏移的查表函数
 * @param table:    三角函数表指针
 * @param size:     数组大小
 * @param theta:    弧度值
 * @param phase:    相位偏移（弧度）
 *============================================================================*/
float Trig_Lookup_WithPhase(const float* table, uint16_t size, float theta, float phase);

/*============================================================================
 * 线性插值查表 - 提高精度
 * @param table:    三角函数表指针
 * @param size:     数组大小
 * @param theta:    弧度值
 * @return:         线性插值后的三角函数值
 *============================================================================*/
float Trig_Lookup_Interpolated(const float* table, uint16_t size, float theta);

#endif
