#include "PLL.h"

PIDStructure pid_PLL;

float theta = 0, w = 100*PI;
uint8_t PLL_Locked = 0;
uint32_t lockHold = 0;

IIRStructure iirInputSec1Struct, iirInputSec2Struct;
const float iirInputSec1Num[3] = {0.005808126894364891434907605116677586921, 2*0.005808126894364891434907605116677586921, 0.005808126894364891434907605116677586921};	//fs=2000Hz
const float iirInputSec1Den[2] = {-1.863800492075235348821138359198812395334, 0.887032999652694775782890701520955190063};
const float iirInputSec2Num[3] = {0.005378494217712603310543872936477782787 ,2*0.005378494217712603310543872936477782787, 0.005378494217712603310543872936477782787};	//fs=2000Hz
const float iirInputSec2Den[2] = {-1.725933395036940654065915623505134135485, 0.747447371907790980571917316410690546036};

IIRStructure iirPLLStruct;
const float iirPLLNum[3] = {0.000000616165760428763223548512782679065, 2*0.000000616165760428763223548512782679065, 0.000000616165760428763223548512782679065};
const float iirPLLDen[2] = {-1.99777855944293181167381590057630091905, 0.997781024105973468607544418773613870144};

/*
锁相环初始化函数
使用示例：
PLL_Init();
注释掉的部分可以和PLL_Calc函数注释掉的部分一起用，输出方波
*/

void PLL_Init(void)
{
	PID_Init(&pid_PLL, 8, 40, 1.f/FREQ, -5*2*PI, 5*2*PI, 10*2*PI);
	pid_PLL.ref = 0;
	IIR2nd_Init(&iirPLLStruct, iirPLLNum, iirPLLDen);
	IIR2nd_Init(&iirInputSec1Struct, iirInputSec1Num, iirInputSec1Den);
	IIR2nd_Init(&iirInputSec2Struct, iirInputSec2Num, iirInputSec2Den);
	
//	GPIO_InitTypeDef  GPIO_InitStructure;

//	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOF, ENABLE);

//	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0;
//	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;
//	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
//	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
//	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
//	GPIO_Init(GPIOF, &GPIO_InitStructure);
}

/*
锁相环计算函数，返回角度0-2PI，锁相之后，LED0亮
相位角theta是全局变量，直接调用即可
使用示例：
PLL_Calc(a);
a为正弦波，并且不能有偏置
*/

void PLL_Calc(float input) //20kHz	//output theta 0-2PI
{
	static float phaseError = 0, iirInput, IIRtheta;
	static int8_t phaseErrorNoFiltered = 0;
	static uint8_t inSgn, inSgnBkp, outSgn, outSgnBkp;
	static uint32_t inPosEdgeHold = 0;
	
	iirInput  = IIR2nd_Calc(&iirInputSec2Struct, IIR2nd_Calc(&iirInputSec1Struct, input));
	
	if(iirInput > 0.f)
		inSgn = 1;
	else
		inSgn = 0;
	if(inSgnBkp == 0 && inSgn == 1 && inPosEdgeHold == 0)
	{
		phaseErrorNoFiltered += 1;
		inPosEdgeHold = 0.7f * FREQ / w;
	}
	if(inPosEdgeHold != 0)
		inPosEdgeHold--;
	inSgnBkp = inSgn;
	
	if((IIRtheta < PI/2.f) || (IIRtheta > PI*3.f/2.f))
		outSgn = 1;
	else
		outSgn = 0;
	if(outSgnBkp == 0 && outSgn == 1)
		phaseErrorNoFiltered -= 1;
	outSgnBkp = outSgn;
	
	if(phaseErrorNoFiltered < -5)
		phaseErrorNoFiltered = -5;
	else if(phaseErrorNoFiltered > 5)
		phaseErrorNoFiltered = 5;
	
	phaseError = 2 * PI *IIR2nd_Calc(&iirPLLStruct, phaseErrorNoFiltered);
	w = PID_Calc(&pid_PLL, -1 * phaseError) + 100.f * PI;
	IIRtheta += w / FREQ;
	if(IIRtheta > 2.f * PI)
		IIRtheta -= 2.f * PI;
	
	theta = IIRtheta + 8.357e-4f * w;

	if(theta > 2.f * PI)
		theta -= 2.f * PI;	
	
	if(phaseError < 0.1f && phaseError > -0.1f) //3degree 1s
	{
		if(lockHold < 20000)
			lockHold ++;
	}
	else if(lockHold > 0)
		lockHold --;
	
	if(!PLL_Locked && lockHold > 19800)
		PLL_Locked = 1;
	else if(PLL_Locked && lockHold < 15000)
	{
		lockHold = 0;
		PLL_Locked = 0;
	}
	
//	if(PLL_Locked)
//		LED0 = 0;
//	else
//		LED0 = 1;

//	if(theta < 0.5f*PI || theta > 1.5f*PI)
//		GPIO_SetBits(GPIOF, GPIO_Pin_0);
//	else
//		GPIO_ResetBits(GPIOF, GPIO_Pin_0);
	
}

