#include "IIR.h"

void IIR2nd_Init(IIRStructure* S, const float* pNum, const float* pDen)
{
	S->Num[0] = pNum[0];
	S->Num[1] = pNum[1];
	S->Num[2] = pNum[2];
	S->Den[0] = pDen[0];
	S->Den[1] = pDen[1];
}

void IIR2nd_Gain_Init(IIRStructure* S, const float* pNum, const float* pDen, float Gain)
{
	S->Num[0] = pNum[0] * Gain;
	S->Num[1] = pNum[1] * Gain;
	S->Num[2] = pNum[2] * Gain;
	S->Den[0] = pDen[0];
	S->Den[1] = pDen[1];
}

float IIR2nd_Calc(IIRStructure* S, float input)
{
	float out = 0;
	out = S->Num[0] * input + S->Num[1] * S->inBuf[0] + S->Num[2] * S->inBuf[1] - S->Den[0] * S->outBuf[0] - S->Den[1] * S->outBuf[1];
	S->inBuf[1] = S->inBuf[0];
	S->inBuf[0] = input;
	S->outBuf[1] = S->outBuf[0];
	S->outBuf[0] = out;
	return out;
}
