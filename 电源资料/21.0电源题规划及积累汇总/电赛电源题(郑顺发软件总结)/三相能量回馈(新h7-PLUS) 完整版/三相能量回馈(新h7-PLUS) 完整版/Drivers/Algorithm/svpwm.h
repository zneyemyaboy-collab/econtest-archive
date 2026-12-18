#ifndef _SVPWM_H
#define _SVPWM_H

#include "sys.h"
typedef struct {
	//输入
    float I_a;//传感器数据
    float I_b;
    float I_c;
	float I_alpha;
	float I_beta;
	float Iq;
	float Id;
	//输出
	float t_alpha;//输出给PWM的数据
	float t_beta;
	float tq;
	float td;
	  float t_a;
    float t_b;
    float t_c;
	
	float Udc;//母线电压
} SVPWM;
extern u16 Mid_Value;
void clarke_transform(SVPWM* svpwm);
void inv_clarke_transform(SVPWM* svpwm);
void park_transform(SVPWM* svpwm, float theta);
void inv_park_transform(SVPWM* svpwm, float theta );
void SVPWM_transform( SVPWM* svpwm,float theat);
void setSvpwm(SVPWM* svpwm);
void SVPWM_transform1( SVPWM* svpwm,float theat);
void setSvpwm1(SVPWM* svpwm);
#endif