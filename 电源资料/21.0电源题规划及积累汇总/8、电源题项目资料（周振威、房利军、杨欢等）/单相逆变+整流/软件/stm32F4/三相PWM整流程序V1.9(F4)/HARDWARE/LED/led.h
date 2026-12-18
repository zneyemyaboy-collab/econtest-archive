#ifndef __LED_H
#define __LED_H
#include "sys.h"


//LED端口定义
#define LED1 PBout(7)	 // PB7
#define LED2 PBout(8)	 // PB8	 

void LED_Init(void);//初始化		 

#endif
