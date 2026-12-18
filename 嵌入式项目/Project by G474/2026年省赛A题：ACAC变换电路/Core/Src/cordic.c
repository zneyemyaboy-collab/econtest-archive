#include "cordic.h"

CORDIC_HandleTypeDef hcordic;

volatile uint16_t cordic_timeout_cnt = 0;  /* 等待结果超时计数：非零说明 CORDIC 没出结果（调试观察用） */

#define CORDIC_PI_F         (3.14159265358979323846f)
#define CORDIC_TWO_PI_F     (6.28318530717958647692f)
#define CORDIC_RAD_TO_Q31   (2147483648.0f / CORDIC_PI_F)
#define CORDIC_Q31_TO_FLOAT (1.0f / 2147483648.0f)

static inline float cordic_wrap_angle(float angle_rad)
{
  if (angle_rad > CORDIC_PI_F)
  {
    angle_rad -= CORDIC_TWO_PI_F;
  }
  else if (angle_rad < -CORDIC_PI_F)
  {
    angle_rad += CORDIC_TWO_PI_F;
  }

  return angle_rad;
}

static inline int32_t cordic_float_to_q31(float angle_rad)
{
  return (int32_t)(angle_rad * CORDIC_RAD_TO_Q31);
}

static inline float cordic_q31_to_float(int32_t q31)
{
  return (float)q31 * CORDIC_Q31_TO_FLOAT;
}

void MX_CORDIC_Init(void)
{
  hcordic.Instance = CORDIC;

  if (HAL_CORDIC_Init(&hcordic) != HAL_OK)
  {
    Error_Handler();
  }

  CORDIC_ConfigTypeDef cfg = {0};
  cfg.Function  = CORDIC_FUNCTION_COSINE;
  cfg.Precision = CORDIC_PRECISION_4CYCLES;
  cfg.Scale     = CORDIC_SCALE_0;
  cfg.NbWrite   = CORDIC_NBWRITE_1;
  cfg.NbRead    = CORDIC_NBREAD_2;
  cfg.InSize    = CORDIC_INSIZE_32BITS;
  cfg.OutSize   = CORDIC_OUTSIZE_32BITS;

  if (HAL_CORDIC_Configure(&hcordic, &cfg) != HAL_OK)
  {
    Error_Handler();
  }
}

void HAL_CORDIC_MspInit(CORDIC_HandleTypeDef *cordicHandle)
{
  if ((cordicHandle != NULL) && (cordicHandle->Instance == CORDIC))
  {
    __HAL_RCC_CORDIC_CLK_ENABLE();
  }
}

void HAL_CORDIC_MspDeInit(CORDIC_HandleTypeDef *cordicHandle)
{
  if ((cordicHandle != NULL) && (cordicHandle->Instance == CORDIC))
  {
    __HAL_RCC_CORDIC_CLK_DISABLE();
  }
}

void cordic_sin_cos_fast(float angle_rad, float *p_sin, float *p_cos)
{
  if ((p_sin == NULL) || (p_cos == NULL))
  {
    return;
  }

  int32_t input_q31 = cordic_float_to_q31(cordic_wrap_angle(angle_rad));

  CORDIC->WDATA = (uint32_t)input_q31;

  {
    uint32_t guard = 1000U;   /* 超时保险：CORDIC 正常几个周期就出结果，
                                 若硬件异常死等会卡死整个控制中断（表现为整机假死） */
    while ((CORDIC->CSR & CORDIC_CSR_RRDY) == 0U)
    {
      if (--guard == 0U)
      {
        cordic_timeout_cnt++;
        *p_sin = 0.0f;
        *p_cos = 1.0f;
        return;
      }
    }
  }

  /* 先读出余弦值，再读出正弦值 */
  *p_cos = cordic_q31_to_float((int32_t)CORDIC->RDATA);
  *p_sin = cordic_q31_to_float((int32_t)CORDIC->RDATA);
}

float cordic_sin_fast(float angle_rad)
{
  float s = 0.0f;
  float c = 0.0f;
  cordic_sin_cos_fast(angle_rad, &s, &c);
  return s;
}

float cordic_cos_fast(float angle_rad)
{
  float s = 0.0f;
  float c = 0.0f;
  cordic_sin_cos_fast(angle_rad, &s, &c);
  return c;
}
