#include <reg52.h>
#include "key.h"
#include "motor.h"
#include "beep.h"
#include "seg.h"

int num = 0;

void main(void)
{
	while(1)
	{
		car_find_line();
		if(key_get_value(KEY1) == KEY_DOWN) 
		{
            delay_ms(10); // 消抖
            if(key_get_value(KEY1) == KEY_DOWN) 
			{
                car_advance(); // 切换为前进状态
                while(key_get_value(KEY1) == KEY_DOWN)
			 	{
                    display(); // 等待按键释放
                }
           } 
		}
	}
}