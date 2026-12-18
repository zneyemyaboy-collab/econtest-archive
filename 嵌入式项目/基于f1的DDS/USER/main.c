#include "stm32f10x.h"
#include "SPWM.h"
#include "SinCode.h"
int main(void)
{	
	u32 freq;
	float Um;
	Um= 1.5;
	freq=100;
	SinWave_Init(freq,Um);
   
	while(1)
	{
		
	}
}
