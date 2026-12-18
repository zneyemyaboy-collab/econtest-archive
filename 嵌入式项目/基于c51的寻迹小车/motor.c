#include <reg52.h>
#include "key.h"
#include "motor.h"

/*小车前进*/
void car_advance(void)
{
	LA=0;
	LB=1;
	RA=0;
	RB=1;
}

void car_back(void)
{
	LA=1;
	LB=0;
	RA=1;
	RB=0;
}

void car_left(void)
{
	LA=1;
	LB=0;
	RA=0;
	RB=1;
}

void car_right(void)
{
	LA=0;
	LB=1;
	RA=1;
	RB=0;
}

/*小车左转PWM控制	
@duty:占空比
*/

void car_left_ctrl(int duty)
{
	if(duty<0 || duty>10)
	{
		duty=10;
	}
	//右轮全速前进		
	RA=0;
	RB=1;

	LA=0;
	LB=0;
	delay_ms(10-duty); //左轮停止
	LB=1;
	delay_ms(duty);//左轮前进
		
}

/*循迹功能小车*/
#define BASE_STOP_TIME 96   // 直行低电平时间
#define BASE_RUN_TIME  4   // 直行高电平时间
#define TURN_STOP_TIME 4   // 转弯低电平时间
#define TURN_RUN_TIME  6   // 转弯高电平时间

void car_find_line(void) 
{
    if(REDL==0 && REDR==0)  // 两个传感器识别到地面
    {
        LA=0; LB=0; delay_ms(BASE_STOP_TIME);
        LB=1;      delay_ms(BASE_RUN_TIME);
        RA=0; RB=0; delay_ms(BASE_STOP_TIME);
        RB=1;      delay_ms(BASE_RUN_TIME);
    }
    else if(REDL==1 && REDR==1)  // 两个传感器识别到黑带
    {
        LA=0; LB=0; RA=0; RB=0;
    }
    else if(REDL==1 && REDR==0)  // 左传感器识别到黑带，右传感器识别到地面
    {
        LA=0; LB=0; delay_ms(TURN_STOP_TIME);
        LB=1;      delay_ms(TURN_RUN_TIME);
        RA=0;      delay_ms(TURN_STOP_TIME);
        RA=1;      delay_ms(TURN_RUN_TIME);
        RB=0;
    }
    else if(REDL==0 && REDR==1)  // 右传感器识别到黑带，左传感器识别到地面
    {
        LA=0;      delay_ms(TURN_STOP_TIME);
        LA=1;      delay_ms(TURN_RUN_TIME);
        LB=0;
        RA=0; RB=0; delay_ms(TURN_STOP_TIME);
        RB=1;      delay_ms(TURN_RUN_TIME);
    }
}