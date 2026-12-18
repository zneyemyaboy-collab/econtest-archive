#ifndef __MAIN_H__
#define __MAIN_H__

/*************************************头文件************************************/
//系统头文件
#include "sys.h"
#include "usart.h"
#include "delay.h"
//算法头文件
#include "pfc.h"
#include "pid.h"
#include "math.h"
//外设头文件
#include "MPU.h"
#include "led.h"
#include "key.h"
#include "DAC.h"
#include "ADC.h"
#include "spwm.h"
#include "lcd.h"
//#include "EPD_GUI.h"
//#include "Pic.h"
#include "OLED.h"
#include "svpwm.h"
/************************************变量定义***********************************/


/************************************函数定义***********************************/
void Init_ALL(void);           //初始化外设
void Init_data(void);          //初始化所有数据




#endif