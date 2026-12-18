#include <reg52.h>
#include "key.h"

/*获取按键状态
@key_num:指定获取哪个按键的状态
retval:按键的状态
*/
int key_get_value(int key_num)
{
	if(key_num==KEY1)
	return !!(P3&1<<3);//!!把真变成1
	else  if(key_num==KEY2)
	return !!(P3&1<<4);//!!把真变成1
	else  if(key_num==KEY3)
	return !!(P3&1<<6);//!!把真变成1
	else  if(key_num==KEY4)
	return !!(P3&1<<7);//!!把真变成1
	return KEY_UNKOWN;
}

/*毫秒延时函数*/
void delay_ms(int n)
{
	uchar i;
	while(n--)
	for(i=0;i<113;i++);
}


