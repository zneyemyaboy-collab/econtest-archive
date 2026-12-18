#ifndef __KEY_H
#define __KEY_H	 
#include "sys.h"


#define KEY0  GPIO_ReadInputDataBit(GPIOE,GPIO_Pin_4)//读取按键0
#define KEY1  GPIO_ReadInputDataBit(GPIOE,GPIO_Pin_3)//读取按键1
#define KEY2  GPIO_ReadInputDataBit(GPIOE,GPIO_Pin_2)//读取按键2 
#define WK_UP   GPIO_ReadInputDataBit(GPIOA,GPIO_Pin_0)//读取按键3(WK_UP) 
#define KEY12  GPIO_ReadInputDataBit(GPIOB,GPIO_Pin_12)//读取按键0
#define KEY13  GPIO_ReadInputDataBit(GPIOB,GPIO_Pin_13)//读取按键1
#define KEY15  GPIO_ReadInputDataBit(GPIOB,GPIO_Pin_15)//读取按键2 
#define KEY10   GPIO_ReadInputDataBit(GPIOB,GPIO_Pin_10)//读取按键3(WK_UP) 
 

#define KEY0_PRES 	1	//KEY0按下
#define KEY1_PRES	2	//KEY1按下
#define KEY2_PRES	3	//KEY2按下
#define WKUP_PRES   4	//KEY_UP按下(即WK_UP/KEY_UP)
//#define KEY5_PRES		5
////#define KEY6_PRES		6
//#define KEY7_PRES		7
//#define KEY10_PRES		10

void Key_Init(void);//IO初始化
//u8 KEY_Scan();  	//按键扫描函数
#endif
