#ifndef __KEY_H
#define __KEY_H	 
#include "sys.h"
	 


#define KEY1 PEin(0)    
#define KEY2 PEin(1)	  
#define KEY3 PEin(2)	  
#define KEY4 PEin(3)   
#define KEY5 PEin(4)   
#define KEY6 PEin(5)	  
#define KEY7 PEin(6)   
#define KEY8 PEin(7)	  






void KEY_Init(void);//IO初始化
u8 KEY_Scan(u8);   //按键扫描函数  

#endif
