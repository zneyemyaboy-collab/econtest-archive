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
#include "svpwm.h"
#include "math.h"
//外设头文件
#include "MPU.h"
#include "led.h"
#include "key.h"
#include "DAC.h"
#include "ADC.h"
#include "spwm.h"
#include "lcd.h"

/************************************变量定义***********************************/
SOGI_PLL_DATA_DEF spll_data_U,PFC;     //锁相环数据

uint16_t Vac = 0,Iac = 0;          //交流电压的基波分量 
uint16_t Vo = 0;                   //母线电压
float Vacg,Iacg,Vog;

float uref = 3.3f / 65536.0f;      //每个单位的数字值对应的电压值
u16 Mid_Value = 5000;              //计数器中间值  10000/2 
float Cos_wave_u = 0;              //余弦波形的值

float PF=1.0;                      //功率因数控制

float D1,D2;                       //占空比控制
const float max=0.8;

float K_iac = 2.4778;
float K_vo = 40.41;

uint8_t I_loop=0; 
uint8_t main_mode=0;
uint8_t mode=0;
uint8_t L_mode=8;
uint8_t Key_val=0;
float set_k=0.01;

uint16_t DC_AC_v=0;
float DC_AC_vg=0;
float DC_AC_vgg=0;
float set_DC_AC_v=20.0;
float vk=40.51;
uint8_t U_loop=0;
float UPID=0;

PID_TypeDef DC_AC_loop;

uint8_t PFC_mode=0;
/************************************函数定义***********************************/
void Init_ALL(void);           //初始化外设
void Init_data(void);          //初始化所有数据
void Key_Control(void);        //按键控制
void Menu_Show(void);          //屏幕显示



#endif