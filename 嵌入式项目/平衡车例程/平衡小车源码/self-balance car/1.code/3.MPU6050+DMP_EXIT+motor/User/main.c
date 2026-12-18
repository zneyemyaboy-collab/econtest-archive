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
uint8_t ID;
uint8_t MPU6050_EXIT_Flag;
uint16_t Econder_Left,Econder_Right;
int main(void)
{
	OLED_Init();
//	MPU6050_Init();
//	MPU6050_EXIT_Init();
	PWM_Init();
	Motor_Init();
	Encoder_Init();
	Encoder1_Init();
	Timer_Init();
	
//	OLED_ShowString(1, 1, "ID:");
//	ID = MPU6050_GetID();
//	OLED_ShowHexNum(1, 4, ID, 2);
	
	 OLED_ShowString(1, 1, "EconderLeft:");
   OLED_ShowString(3, 1, "EconderRight:");
	
	while (1)
	{
		
		LeftMotor_Speed(100);
		RightMotor_Speed(100);
		
		 OLED_ShowSignedNum(2, 1, Econder_Left,5);
		 OLED_ShowSignedNum(4, 1, Econder_Right, 5);
		
		
//		if(MPU6050_EXIT_Flag==1)
//		{
//			MPU6050_EXIT_Flag=0;
//			IMU_getEuleranAngles();
//		}
		
//		OLED_ShowSignedNum(2, 1, imu_data.AX, 5);
//		OLED_ShowSignedNum(3, 1, imu_data.AY, 5);
//		OLED_ShowSignedNum(4, 1, imu_data.AZ, 5);
//		
//		OLED_ShowSignedNum(2, 8, imu_data.GX, 5);
//		OLED_ShowSignedNum(3, 8, imu_data.GY, 5);
//		OLED_ShowSignedNum(4, 8, imu_data.GZ, 5);
//		
//		OLED_ShowSignedNum(2, 8, imu_Angle.Pitch, 5);
//		OLED_ShowSignedNum(3, 8, imu_Angle.Roll, 5);
//		OLED_ShowSignedNum(4, 8, imu_Angle.Yaw, 5);
		
		
	}
}

//void EXTI0_IRQHandler(void)
//{
//	if (EXTI_GetITStatus(EXTI_Line0) == SET)
//	{
//		/*如果出现数据乱跳的现象，可再次判断引脚电平，以避免抖动*/
//		if (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_0) == 0)
//		{
//			MPU6050_EXIT_Flag=1;
//			
//		}
//		EXTI_ClearITPendingBit(EXTI_Line0);
//	}
//}


void TIM4_IRQHandler(void)
{
	if (TIM_GetITStatus(TIM4, TIM_IT_Update) == SET)
	{
		Econder_Left = Encoder_Get()/11/4/21.3*60;//rpm/min
		
		Econder_Right= Encoder1_Get()/11/4/21.3*60;//rpm/min
		
		TIM_ClearITPendingBit(TIM4, TIM_IT_Update);
		
	}
	
}

