#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "OLED.h"
#include "MPU6050.h"
#include "IMU.h"
#include "MPU6050_EXIT.h"

uint8_t ID;
uint8_t MPU6050_EXIT_Flag;
int main(void)
{
	OLED_Init();
	MPU6050_Init();
	MPU6050_EXIT_Init();
	OLED_ShowString(1, 1, "ID:");
	ID = MPU6050_GetID();
	OLED_ShowHexNum(1, 4, ID, 2);
	
	while (1)
	{
		if(MPU6050_EXIT_Flag==1)
		{
			MPU6050_EXIT_Flag=0;
			IMU_getEuleranAngles();
		}
		
//		OLED_ShowSignedNum(2, 1, imu_data.AX, 5);
//		OLED_ShowSignedNum(3, 1, imu_data.AY, 5);
//		OLED_ShowSignedNum(4, 1, imu_data.AZ, 5);
//		
//		OLED_ShowSignedNum(2, 8, imu_data.GX, 5);
//		OLED_ShowSignedNum(3, 8, imu_data.GY, 5);
//		OLED_ShowSignedNum(4, 8, imu_data.GZ, 5);
		
		OLED_ShowSignedNum(2, 8, imu_Angle.Pitch, 5);
		OLED_ShowSignedNum(3, 8, imu_Angle.Roll, 5);
		OLED_ShowSignedNum(4, 8, imu_Angle.Yaw, 5);
		
		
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
