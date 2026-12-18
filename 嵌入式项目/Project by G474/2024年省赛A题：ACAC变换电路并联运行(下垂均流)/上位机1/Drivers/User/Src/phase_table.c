#include "phase_table.h"

//码表取用格式
//theta += Add_theta;
//if (theta >= value_2pi) theta = 0;
//cos_vol = Trig_Lookup(CosTable, TABLE_SIZE, theta);		

/*============================================================================
 * 三角函数表初始化
 * @param table: 存储三角函数值的数组指针
 * @param size:  数组大小（点数）
 * @param type:  TRIG_TYPE_SIN 或 TRIG_TYPE_COS
 *============================================================================*/
void TrigTable_Init(float* table, uint16_t size, uint8_t type)
{
    if (table == NULL || size == 0) return;

    for (uint16_t i = 0; i < size; i++)
    {
        float angle = value_2pi * (float)i / (float)size;
        
        if (type == TRIG_TYPE_SIN)
        {
            table[i] = arm_sin_f32(angle);
        }
        else
        {
            table[i] = arm_cos_f32(angle);
        }
    }
}

/*============================================================================
 * 三角函数查表
 * @param table: 三角函数表指针
 * @param size:  数组大小
 * @param theta: 弧度值 (0 ~ 2*PI)
 * @return:      对应的三角函数值
 *============================================================================*/
float Trig_Lookup(const float* table, uint16_t size, float theta)
{
    if (table == NULL || size == 0) return 0.0f;

    while (theta < 0.0f) theta += value_2pi;
    while (theta >= value_2pi) theta -= value_2pi;

    uint16_t idx = (uint16_t)(theta * (float)size / value_2pi) % size;
    
    return table[idx];
}

/*============================================================================
 * 带相位偏移的查表
 * @param table: 三角函数表指针
 * @param size:  数组大小
 * @param theta: 弧度值
 * @param phase: 相位偏移（弧度）
 *============================================================================*/
float Trig_Lookup_WithPhase(const float* table, uint16_t size, float theta, float phase)
{
    float adjusted_theta = theta + phase;
    return Trig_Lookup(table, size, adjusted_theta);
}

/*============================================================================
 * 线性插值查表 - 提高精度
 * @param table: 三角函数表指针
 * @param size:  数组大小
 * @param theta: 弧度值
 * @return:      线性插值后的三角函数值
 *============================================================================*/
float Trig_Lookup_Interpolated(const float* table, uint16_t size, float theta)
{
    if (table == NULL || size == 0) return 0.0f;

    while (theta < 0.0f) theta += value_2pi;
    while (theta >= value_2pi) theta -= value_2pi;

    float exact_idx = theta * (float)size / value_2pi;
    uint16_t idx0 = (uint16_t)exact_idx;
    uint16_t idx1 = (idx0 + 1) % size;
    
    float frac = exact_idx - (float)idx0;
    
    return table[idx0] * (1.0f - frac) + table[idx1] * frac;
}
