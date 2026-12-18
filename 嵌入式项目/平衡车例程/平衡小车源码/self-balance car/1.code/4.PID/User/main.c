#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "OLED.h"
#include "MPU6050.h"
#include "IMU.h"
#include "MPU6050_EXIT.h"
#include "PWM.h"
#include "Motor.h"
#include "Encoder.h"
#include "Timer.h"
#include "PID.h"

uint8_t ID;
uint8_t MPU6050_EXIT_Flag;

int16_t Econder_Left,Econder_Right;//左右编码器的速度

float Expect_Angle=5;// 机械中值
float Expect_Speed=0;// 转向时候期待的速度
float Expect_TurnAngle=0;

int Vertical_out;// 直立环的输出
int Velocity_out;// 速度环的输出
int Turn_out;// 转向环的输出

int LeftMotor_out,RightMotor_out;// 左右电机的输出
int PMW_out;// 最终的输出

int main(void)
{
	OLED_Init();
	MPU6050_Init();
	MPU6050_EXIT_Init();
	PWM_Init();
	Motor_Init();
	Encoder_Init();
	Encoder1_Init();
//	Timer_Init();
	
	OLED_ShowString(1, 1, "ID:");
	ID = MPU6050_GetID();
	OLED_ShowHexNum(1, 4, ID, 2);
	
	
		
	while (1)
	{
		
		if(MPU6050_EXIT_Flag==1)
		{
			MPU6050_EXIT_Flag=0;
			//编码器速度的获取
			Econder_Left=Encoder_Get();
			Econder_Right=Encoder1_Get();
			//MPU6050的值的获取
			IMU_getEuleranAngles();
			
			Vertical_out=Vertical(Expect_Angle,imu_Angle.Pitch,imu_data.GY);//直立环的输出
			
			Velocity_out=Velocity( Expect_Speed,Econder_Left,Econder_Right);//速度环的输出
			
			Turn_out= Turn(Expect_TurnAngle,imu_data.GZ);//转向环的输出
			
			LeftMotor_out=Vertical_out+Velocity_out-Turn_out;
			RightMotor_out=Vertical_out+Velocity_out+Turn_out;
			
			Motor_Limitation(&LeftMotor_out,&RightMotor_out);//限制幅度
			
			LeftMotor_Speed(LeftMotor_out);// 左电机的最终输出
			RightMotor_Speed(RightMotor_out);// 右电机的最终输出
			
		}
		
//		OLED_ShowSignedNum(2, 1, imu_data.AX, 5);
//		OLED_ShowSignedNum(3, 1, imu_data.AY, 5);
//		OLED_ShowSignedNum(4, 1, imu_data.AZ, 5);
//		
//		OLED_ShowSignedNum(2, 8, imu_data.GX, 5);
//		OLED_ShowSignedNum(3, 8, imu_data.GY, 5);
//		OLED_ShowSignedNum(4, 8, imu_data.GZ, 5);
//		
		OLED_ShowSignedNum(2, 8, imu_Angle.Pitch, 5);
//		OLED_ShowSignedNum(3, 8, imu_Angle.Roll, 5);
//		OLED_ShowSignedNum(4, 8, imu_Angle.Yaw, 5);
		
		
	}
	
}

void EXTI0_IRQHandler(void)
{
	if (EXTI_GetITStatus(EXTI_Line0) == SET)
	{
		/*如果出现数据乱跳的现象，可再次判断引脚电平，以避免抖动*/
		if (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_0) == 0)
		{
			MPU6050_EXIT_Flag=1;
			
		}
		EXTI_ClearITPendingBit(EXTI_Line0);
	}
}


//void TIM4_IRQHandler(void)
//{
//	if (TIM_GetITStatus(TIM4, TIM_IT_Update) == SET)
//	{
//		Econder_Left = Encoder_Get()/11/4/21.3*60;//rpm/min
//		
//		Econder_Right= Encoder1_Get()/11/4/21.3*60;//rpm/min
//		
//		TIM_ClearITPendingBit(TIM4, TIM_IT_Update);
//		
//	}
//	
//}

