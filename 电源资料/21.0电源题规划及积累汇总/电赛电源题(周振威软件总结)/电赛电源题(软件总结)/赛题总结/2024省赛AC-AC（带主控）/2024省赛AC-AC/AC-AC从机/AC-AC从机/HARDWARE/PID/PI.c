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

