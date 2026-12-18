#ifndef __IRQ_TASK_H
#define __IRQ_TASK_H

#include "sys.h"
#include <math.h>
#include <pi_controller.h>
#include "svpwm.h"
#include "transformation.h"
#include "PFC.h"

#define M_PI 3.1415926f

extern float _MAX_CURRENT;
extern float Ia,Ib,Iq_real,Id_real,Iq_ref,Id_ref,Ud,Uq,sinevalue,cosinevalue;
extern uint16_t *switchtime[3];

extern float t_a;
extern float t_b;
extern float t_c;
extern PLL pll;
extern uint16_t PWM_flag;
extern PID pid_controller_d;
extern PID pid_controller_q;
extern SOGI_PLL_DATA_DEF PFC;

extern float vol;
#endif