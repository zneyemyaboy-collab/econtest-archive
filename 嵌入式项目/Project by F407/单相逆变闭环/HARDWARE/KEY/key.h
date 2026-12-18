#ifndef __KEY_H
#define __KEY_H	 
#include "sys.h" 

/*下面的方式是通过直接操作库函数方式读取IO*/

#define KEY1 		GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_15)
#define KEY2 		GPIO_ReadInputDataBit(GPIOD, GPIO_Pin_9)
#define KEY3 		GPIO_ReadInputDataBit(GPIOD, GPIO_Pin_11)
#define KEY4 		GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_13) 
#define KEY5 		GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_11)




#define KEY1_PRES	1	// KEY1按下
#define KEY2_PRES	2	// KEY2按下
#define KEY3_PRES	3	// KEY3按下
#define KEY4_PRES	4	// KEY4按下
#define KEY5_PRES	5	// KEY5按下

void KEY_Init(void);	//IO初始化
u8 KEY_Scan(u8);  		//按键扫描函数	
void Key_Control(void); //按键控制函数

#endif
