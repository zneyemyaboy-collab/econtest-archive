#include "stm32f10x.h"                  // Device header
#include "Encoder.h"
#include "IMU.h"
#include "MPU6050.h"
#include "Motor.h"

// 直立环的Kp,Kd
float Vertical_Kp=-300;//-500*0.6
float Vertical_Kd=-1020;//-1700*0.6


// 速度环的Kp,Ki;
float Velocity_Kp=95;//
float Velocity_Ki=0.475;

// 转向环Kp,Kd
extern float Turn_Kp;
float Turn_Kd=-1000;

// 直立环(PD):Kp*Ek+Kd*(Ek-Ek-1)

   int Vertical(float Expect_Angle,float Current_Angle,float gyro_y )
	 {
		 int PWM_out;
			PWM_out=Vertical_Kp*(Current_Angle-Expect_Angle)+Vertical_Kd*gyro_y;
		 return PWM_out;
	 }
	   
// 速度环(Pi控制)	：Kp*Ek+Ki*Ek_Sum
	 
	 int Velocity(float Expect_Speed,float Encoder_Left,float Encoder_Right)
	 {
		 static int Encoder_Err,Encoder_Err_lowout_last,Encoder_Err_lowout,Encoder_Sum,PWM_out; 
		 
	 Encoder_Err=(Encoder_Left+Encoder_Right)-Expect_Speed;
	 
	 Encoder_Err*=0.3;
	 Encoder_Err_lowout_last*=0.7;
		 
		// 一阶的速度滤波
	 Encoder_Err_lowout=Encoder_Err+Encoder_Err_lowout_last;
		 
	 Encoder_Err_lowout_last=Encoder_Err_lowout;
	 
	 Encoder_Sum+=Encoder_Err_lowout;
		 
		// 幅值进行限制
	 if(Encoder_Sum>8000)
	 {
		 Encoder_Sum=8000;
	 }
	 if(Encoder_Sum<-8000)
	 {
		 Encoder_Sum=-8000;
	 }
	 
	 PWM_out=Velocity_Kp*Encoder_Err_lowout+Velocity_Ki*Encoder_Sum;
     
	 return PWM_out;
	 
 }
	 
	 //转向环
	int Turn(float Expect_Angle,float gyro_z) 
	{
		int PWM_out=0;
		 if(Expect_Angle==0)
		 {
			 PWM_out=Turn_Kd*gyro_z;
		 }
		 else
		 {
			 PWM_out=Turn_Kp*Expect_Angle;
		 }
		 return PWM_out;
		 
	 }

	 
	 
	 
	
	 