#include "rpt.h"

void Rpt_Init(RPT_t* sptr, uint32_t N, uint32_t K, float Kr, float* outArrayPtr, float* errorArrayPtr, float outLimit)
{
	sptr->N = N;
	sptr->K = K;
	sptr->Kr = Kr;
	sptr->outArrayPtr = outArrayPtr;
	sptr->errorArrayPtr = errorArrayPtr;
	sptr->index = 0;
	sptr->outLimit = outLimit;
}

float Rpt_Calc(RPT_t* sptr, float in)
{
	sptr->out = 0.99f * sptr->outArrayPtr[sptr->index] + sptr->Kr * sptr->errorArrayPtr[(sptr->index+sptr->K)%sptr->N];
	if(sptr->out > sptr->outLimit)
		sptr->out = sptr->outLimit;
	if(sptr->out <-sptr->outLimit)
		sptr->out =-sptr->outLimit;

	sptr->outArrayPtr[sptr->index] = sptr->out;
	sptr->errorArrayPtr[sptr->index] = in;
	sptr->index = (sptr->index+1)%sptr->N;
	return sptr->out;
}
