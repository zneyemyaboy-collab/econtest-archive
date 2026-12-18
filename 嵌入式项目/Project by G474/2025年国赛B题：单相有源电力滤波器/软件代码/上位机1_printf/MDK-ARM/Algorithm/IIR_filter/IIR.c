#include "IIR.h"

/*
二阶IIR初始化函数
使用示例：
IIR2nd_Init(&S, pNum, pDen);
S为IIR结构体名称，pNum和pDen为float数组
pNum和pDen的值由matlab中的滤波器设计工具选取
*/
void IIR2nd_Init(IIRStructure* S, const float* pNum, const float* pDen)
{
	S->Num[0] = pNum[0];
	S->Num[1] = pNum[1];
	S->Num[2] = pNum[2];
	S->Den[0] = pDen[0];
	S->Den[1] = pDen[1];
}

/*
二阶IIR计算函数，常用为数字低通滤波器
使用示例：
a_iir = IIR2nd_Calc(&S, a);
S为IIR结构体名称，a为滤波前，a_iir为滤波后
*/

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
