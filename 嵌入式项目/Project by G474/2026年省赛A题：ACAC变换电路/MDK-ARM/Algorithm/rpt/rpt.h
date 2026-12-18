#ifndef RPT_H_
#define RPT_H_

#include "stdint.h"

typedef struct
{
	uint32_t N, K, index;
	float* outArrayPtr;
	float* errorArrayPtr;
	float Kr;
	float out, outLimit;
}RPT_t;

void Rpt_Init(RPT_t* sptr, uint32_t N, uint32_t K, float Kr, float* outArrayPtr, float* errorArrayPtr, float outLimit);
float Rpt_Calc(RPT_t* sptr, float in);

#endif /* RPT_H_ */
