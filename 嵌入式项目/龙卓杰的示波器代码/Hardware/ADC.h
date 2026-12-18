#ifndef __ADC_H
#define __ADC_H	

void MYADC_Init();
u16 ADC_Waveform_Get(u16 *SourceBuff,u16 SourceLenth,double *ResultBuff,u16 ResultLenth);
extern u16 StartX ,EndX;
#endif 