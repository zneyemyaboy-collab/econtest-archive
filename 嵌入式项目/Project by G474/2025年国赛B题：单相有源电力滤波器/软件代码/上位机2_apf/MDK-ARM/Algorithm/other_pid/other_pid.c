#include "pid.h"

/*
PID初始化函数
使用示例：
PID_Init(&pid, 0.1f, 100.f, 1.f/20000.f, 0.1f, 0.9f, 0.4f);
第一个变量为pid结构体名称，第二个为比例常数kp，第三个为积分常数ki，第四个为积分时间Ts，
第五个为pid输出最小值，第六个为pid输出最大值，第七个为积分量绝对值最大值（例如这里是-0.4f-0.4f）
*/

void PID_Init(PIDStructure* sptr, const float kp, const float ki, const float Ts, const float outMin, const float outMax, float const intMax)
{
	sptr->kp = kp; 
	sptr->ki = ki;
	sptr->Ts = Ts;
	sptr->outMax = outMax;
	sptr->outMin = outMin;
	sptr->intMax = intMax;
	sptr->iOut = 0;
	sptr->pOut = 0;
	sptr->out = 0;
}

/*
PID计算函数
使用示例：
D = PID_Calc(&pid, output);
pid为结构体名称，output为需要控制的量（即反馈量，fdb），D为能够控制output的量
例如，Buck中，D为占空比，output为输出电压，给定output的参考值（写一行代码：pid.ref = 16.f;）
然后再使用D = PID_Calc(&pid, output);这一行代码改变占空比D，使得output的实际值与参考值一致。
注意极性：当ref比fdb大的时候，会让pid输出变大，不要把极性弄反。
*/

float PID_Calc(PIDStructure* sptr, const float fdb)
{
	sptr->fdb = fdb;
	sptr->iOut += sptr->ki * (sptr->ref-fdb) * sptr->Ts; 
	if(sptr->iOut > sptr->intMax)
	{
		sptr->iOut = sptr->intMax;
	}
	else if(sptr->iOut < -sptr->intMax)
	{
		sptr->iOut = -sptr->intMax;
	}

	sptr->pOut = sptr->kp * (sptr->ref-fdb);
	
	sptr->out = sptr->pOut + sptr->iOut;
	if(sptr->out >= sptr->outMax)
		sptr->out = sptr->outMax;
	if(sptr->out <= sptr->outMin)
		sptr->out = sptr->outMin;
	return(sptr->out); 
}

void PID_Clear(PIDStructure* sptr)
{
	sptr -> iOut = 0;
}
