#ifndef __SVPWM_H_
#define __SVPWM_H_

#include "sys.h"

/* 最大施加电压 */
#define _U_DC   40
/* 3的平方根 */
#define _SQRT3  1.73205081
/* π除以3 */
#define _PIdiv3 1.04719755
#define M_PI 3.1415926f

void SVPWM_Init();
void INT_TIM3_Config(void);
void Timer3_Start(void);
void svpwm_on();
void svpwm_off();
void svpwm();


extern uint8_t svpwm_flag;
extern float U_alpha, U_beta, svpwm_Theta,svpwm_AddTheta;
extern uint16_t *switchtime[3];
extern uint32_t svpwm_arr;

#endif
