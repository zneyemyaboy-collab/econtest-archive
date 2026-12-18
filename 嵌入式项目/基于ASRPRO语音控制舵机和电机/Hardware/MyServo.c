#include "stm32f10x.h"                  // Device header
#include "pwm.h"

void MyServo_Init(void)
{
	PWM_Init();
	TIM_SetCompare1(TIM3, 1500);  // 1.5ms脉冲（假设72MHz时钟）
    TIM_SetCompare2(TIM3, 1500);
}

float DutyCycle_To_Angle(uint32_t duty_cycle)
{
	return ((duty_cycle-5)*180)/90;//0~95的占空比转化为0~180的舵机转动角度
}

void MyServo_ChangeAngle_Pin7(float Angle)
{
	PWM_SetCompare2(Angle/180*2000+500);
}	

void MyServo_ChangeAngle_Pin6(float Angle)
{
	PWM_SetCompare1(Angle/180*2000+500);
}	

float TinyJudge(float Angle)
{
	if(Angle<=50)
	{
		Angle=50;
	}
	else if(Angle>=130)
	{
		Angle=130;
	}
	return Angle;
}