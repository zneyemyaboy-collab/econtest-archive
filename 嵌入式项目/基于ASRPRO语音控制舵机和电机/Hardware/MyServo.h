#ifndef __MYSERVO_H
#define __MYSERVO_H

void MyServo_Init(void);
float DutyCycle_To_Angle(uint32_t duty_cycle);
void MyServo_ChangeAngle_Pin7(float Angle);
void MyServo_ChangeAngle_Pin6(float Angle);
float TinyJudge(float Angle);

#endif
