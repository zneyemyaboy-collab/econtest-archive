/* ****************************
 * Project description:
 *
 * ADC initialization head file
 *
 * Author: 创新基地 -> 2019 Mao
 *
 * Creation Date: 2021/10/06 - 1
 * ****************************/

#ifndef USER_ADC_H
#define USER_ADC_H

/* ***************************** Include & Define Part     	*****************************/
#include "User_header.h"

#define ADCDataLength 256



extern uint8_t ADC_Sign;
/* ***************************** Function Declaration Part  *****************************/

void User_ADC_Init(void);
void User_ADC_GPIO_Init(void);	
void ADC_DualMode_RegSimult_Init( void );

void ADC_DMA_Init( void );
void ADC_DMA_NVIC_Init( void );
void ADC_TIM3_Init( float fs );

void Get_DCVol( float vol[2] );
void Get_ACVol( double vol1_data[ADCDataLength] , double vol2_data[ADCDataLength] );
uint16_t Get_FreSpectrum( double vol_data[ADCDataLength] , double pha_data[ADCDataLength],double Harm[8] );
void GetData(double *Vol_amp,double *Cur_amp,double *Vol_pha,double *Cur_pha,double *harm_vol,double *harm_cur);
float Set_SamplingFre( float fs );
double User_FixPhase( double pha );
#endif
