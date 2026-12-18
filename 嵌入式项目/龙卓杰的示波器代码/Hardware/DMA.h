#ifndef __DMA_H
#define	__DMA_H	   

#define 	DAC1_DMA1_LENTH			1
void MYDMA1_Config(DMA_Channel_TypeDef*DMA_CHx,u32 cpar,u32 cmar,u16 cndtr);//≈‰÷√DMA1_CHx 
extern u16 DAC1_DMA1_Buff[DAC1_DMA1_LENTH];
void DAC1_DMA1_Reload(u32 speed);
void DAC1_DMA1_Init(void);
void DAC1_BUFF_Reload(void);
void f_set(u8 flag);
void f_set2(void);
extern u8 dac_keep,flag_M;
extern u32 freq_dac,freq_dds;

#endif


