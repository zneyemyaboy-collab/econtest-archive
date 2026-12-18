#ifndef INC_SVPWM_H_
#define INC_SVPWM_H_

#include <math.h>

/* 最大施加电压 */
#define _U_DC   20
/* 3的平方根 */
#define _SQRT3  1.73205081
/* π除以3 */
#define _PIdiv3 1.04719755

#define TIM_ARR 12500

#define M_PI 3.1415926f

typedef struct {
    float phase;         // 当前相位
    float freq;          // 当前频率
    float Kp;            // 比例增益
    float Ki;            // 积分增益
    float integrator;    // 积分器状态
} PLL;

// 定义一个结构体来保存PWM占空比
typedef struct {
    float t_a;
    float t_b;
    float t_c;
} PWM_DutyCycles;

extern float    U_alpha, U_beta, Theta;
extern float    T_halfsample;
extern float    counterfrequency;
extern float    U_max;
extern uint16_t     *switchtime[3];

void svpwm(void);
void svpwm2(void);
void transform(float current_a, float current_b, float theta,float *current_Iq,float *current_Id);

extern float sinevalue;
extern float cosinevalue;
extern float Theta;

void clarke_transform(float I_a, float I_b, float* I_alpha, float* I_beta);
void park_transform(float I_alpha, float I_beta, float theta, float* I_d, float* I_q);
void inv_park_transform(float U_d, float U_q, float theta, float* U_alpha, float* U_beta);
void compute_sin_cos(float theta, float* sine, float* cosine);

void svpwm3(float U_alpha, float U_beta, PWM_DutyCycles *duty_cycles);
void pll_init(PLL *pll, float initial_phase, float initial_freq, float Kp, float Ki);
void pll_update(PLL *pll, float alpha, float beta, float dt);
void get_sin_cos(PLL *pll, float* sine, float* cosine);

#endif /* INC_SVPWM_H_ */
