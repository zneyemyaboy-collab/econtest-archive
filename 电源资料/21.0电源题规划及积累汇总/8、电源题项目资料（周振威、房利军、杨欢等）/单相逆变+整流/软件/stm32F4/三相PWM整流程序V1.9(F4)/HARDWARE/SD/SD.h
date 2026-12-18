#ifndef __SD_H
#define __SD_H
#include "sys.h"


//LED端口定义
#define ACDC_SD PBout(10)	 // PB10
#define DCDC_SD PBout(11)	 // PB11
void SD_Init(void);//初始化		 

#endif
