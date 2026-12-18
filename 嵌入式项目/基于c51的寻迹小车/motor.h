#ifndef __MOTOR_H__
#define __MOTOR_H__


sbit LA = P2^0;//驱动板B-1A引脚
sbit LB = P2^1;//驱动板B-1B引脚
sbit RA = P2^2;//驱动板A-1A引脚
sbit RB = P2^3;//驱动板A-1B引脚

sbit REDL = P2^4;//红外左探头
sbit REDR = P2^5;//红外右探头

void car_advance(void);
void car_back(void);
void car_left(void);
void car_right(void);

void car_left_ctrl(int duty);
void car_find_line(void);


#endif 
