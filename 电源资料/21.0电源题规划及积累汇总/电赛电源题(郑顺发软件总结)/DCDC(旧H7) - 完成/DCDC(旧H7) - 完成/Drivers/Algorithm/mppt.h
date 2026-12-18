#ifndef __MPPT_H
#define __MPPT_H
#include <stm32h7xx.h>
#include "sys.h"
//*********** Structure Definition ********//
typedef struct {
	float  Ipv;//电流输入
	float  Vpv;//电压输入
	float  DeltaPmin;//功率最小变化量
	float  MaxVolt;//输出最大限幅
	float  MinVolt;//输出最小限幅
	float  Stepsize;//步长
	float  VmppOut;//输出电压
	float  DeltaP;//功率变化量
	float  PanelPower;//当前功率
	float  PanelPower_Prev;//上一刻功率
	int16_t mppt_enable;//算法使能
	int16_t mppt_first;//用于初始化
} MPPT_PNO_F;
void MPPT_PNO_F_init(MPPT_PNO_F *v);
void MPPT_PNO_F_FUNC(MPPT_PNO_F *v);
#endif