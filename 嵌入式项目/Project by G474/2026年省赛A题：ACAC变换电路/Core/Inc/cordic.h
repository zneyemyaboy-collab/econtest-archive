#ifndef __CORDIC_FAST_H__
#define __CORDIC_FAST_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

extern CORDIC_HandleTypeDef hcordic;
extern volatile uint16_t cordic_timeout_cnt;   /* CORDIC 等待超时计数（调试观察用，正常恒为0） */

void MX_CORDIC_Init(void);
void cordic_sin_cos_fast(float angle_rad, float *p_sin, float *p_cos);
float cordic_sin_fast(float angle_rad);
float cordic_cos_fast(float angle_rad);

#ifdef __cplusplus
}
#endif

#endif /* __CORDIC_FAST_H__ */
