#ifndef __PID_H
#define __PID_H

int Vertical(float Expect_Angle,float Current_Angle,float gyro_y );
int Velocity(float Expect_Speed,float Encoder_Left,float Encoder_Right);
int Turn(float Expect_Angle,float gyro_z);


#endif

