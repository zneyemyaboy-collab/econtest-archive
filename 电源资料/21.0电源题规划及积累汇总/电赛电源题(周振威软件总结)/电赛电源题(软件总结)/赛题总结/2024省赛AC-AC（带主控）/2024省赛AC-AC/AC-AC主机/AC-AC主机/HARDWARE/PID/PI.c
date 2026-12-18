#include "pi.h"

 void PI_Init(PI_TypeDef *pid,float32_t Kp,float32_t Ki,float32_t max,float32_t min)
 {
     pid->P=Kp;
     pid->I=Ki;
     pid->OutputMax=max;
     pid->OutputMin=min;
 }

 void PI_clc(PI_TypeDef *pid)
 {
     pid->P=0;
     pid->I=0;
     pid->OutputMax=0;
     pid->OutputMin=0;
     pid->LastError=0;
     pid->Output=0;
 }
 
float32_t IncPIDCal(PI_TypeDef *pid, float32_t NowValue, float32_t AimValue)     
{
		float32_t iError;                       
		float32_t cal;                          
		iError =AimValue -NowValue;            
		cal = (pid->P *(iError-pid->LastError))+(pid->I * iError) ;     
		pid->LastError = iError;
		pid->Output+=cal;
		pid->Output = pid->Output > pid->OutputMax?pid->OutputMax:pid->Output;  
		pid->Output = pid->Output <pid->OutputMin?pid->OutputMin:pid->Output; 
		return pid->Output;                  
}

 void PID_Init(PID_TypeDef *pid,float32_t Kp,float32_t Ki,float Kd,float32_t max,float32_t min)
 {
     pid->P=Kp;
     pid->I=Ki;
	   pid->D=Kd;
     pid->OutputMax=max;
     pid->OutputMin=min;
 }

 void PID_clc(PID_TypeDef *pid)
 {
     pid->P=0;
     pid->I=0;
	   pid->D=0;
     pid->OutputMax=0;
     pid->OutputMin=0;
     pid->LastError=0;
     pid->Output=0;
 }
 
float32_t PIDCal(PID_TypeDef *pid, float32_t NowValue, float32_t AimValue)     
{
    float32_t iError;                       
    float32_t cal;                          
    float32_t dError; // 新增的微分误差变量

    iError = AimValue - NowValue; // 当前误差
    dError = iError - pid->LastError; // 微分误差

    // 计算增量控制输出，包括P、I和D项
    cal = (pid->P * dError) + (pid->I * iError) + (pid->D * (dError - pid->PrevError));
    
    // 更新误差值
    pid->PrevError = pid->LastError; // 保存上一次误差
    pid->LastError = iError;

    // 计算总输出
    pid->Output += cal;

    // 限制输出范围
    pid->Output = pid->Output > pid->OutputMax ? pid->OutputMax : pid->Output;  
    pid->Output = pid->Output < pid->OutputMin ? pid->OutputMin : pid->Output; 

    return pid->Output;                  
}

