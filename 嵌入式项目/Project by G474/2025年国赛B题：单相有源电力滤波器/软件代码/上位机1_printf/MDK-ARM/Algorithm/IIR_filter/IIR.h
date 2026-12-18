#ifndef _IIR_H_
#define _IIR_H_

typedef struct
{
	float inBuf[2];
	float outBuf[2];
	float Num[3];
	float Den[2];
} IIRStructure;

void IIR2nd_Init(IIRStructure* S, const float* pNum, const float* pDen);
float IIR2nd_Calc(IIRStructure* S, float input);

#endif
