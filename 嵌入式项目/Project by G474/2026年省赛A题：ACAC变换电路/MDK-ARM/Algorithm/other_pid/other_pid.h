#ifndef _PID_H
#define _PID_H

typedef struct
{
	float ref;
	float kp; 
	float ki; 
	float Ts;
	float fdb;
	float out;
	float outMax;
	float outMin;
	float intMax;
	float iOut;
	float pOut;
}PIDStructure;

void PID_Init(PIDStructure* sptr, const float kp, const float ki, const float Ts, const float outMin, const float outMax, float const intMax);
float PID_Calc(PIDStructure* sptr, const float fdb);
void PID_Clear(PIDStructure* sptr);

	
#endif

