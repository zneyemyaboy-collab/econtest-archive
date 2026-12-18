#ifndef __USER_H
#define __USER_H

/******************************    头文件引用区域    *************************/
#include <stdio.h>
#include <stdint.h>
#include <stdarg.h>
#include <math.h>

#include "stm32f10x.h"                  // Device header 
#include "Delay.h"
#include "usart.h"
#include "usart3.h"
#include "LED.h"
#include "OLED.h"
#include "OLED_Data.h"
#include "exti.h"
#include "Key.h"
#include "adc.h"
#include "Timer.h"
#include "FFT.h"
#include "Encoder.h"




/******************************    函数定义区域    *************************/
void Init_ALL( void );                      //初始化函数
void OLED_Show_Wave( void );                //OLED显示波形函数
void OLED_Show_Date( float fre_sam );                //OLED显示数据函数
void OLED_Show_SPEC( float fre_sam );       //OLED显示频谱图函数
void Printf(int i, char *format, ... );     //打印数据函数
float Obtain_Fre( void );                   //获取fre_sample采集频率下的频率的函数
void Right_Fre( void );                     //获取正确的频率
uint8_t Judge_Wave( void );                 //判断此时波形的类型




#endif
