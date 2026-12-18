#ifndef __DRIVE_USART_H
#define __DRIVE_USART_H

#include "User_header.h"
#include "stdint.h"
#include "stdarg.h"
#include "stdio.h"
#include "string.h"

#define U6_RX_SIZE 2048
#define U6_TX_SIZE 2048
#define U6_RX_MAX 200

#define NUM 15

typedef struct{
			uint8_t *pu8Start;
			uint8_t *pu8End;
}UCB_URxBuffptr;

typedef struct{
			uint16_t URxCounter;
			UCB_URxBuffptr URxDataPtr[NUM];//为pURxDataIN、OUT、END指针提供地址，每一个包含每次接收的开始和结尾
			UCB_URxBuffptr *pURxDataIN;//每一次接收的U6_RxBuff的骑士和结束的位置
			UCB_URxBuffptr *pURxDataOUT;
			UCB_URxBuffptr *pURxDataEND;
}UCB_CB;		//串口控制结构体


extern UCB_CB  U6CB; 
extern uint8_t U6_RxBuff[U6_RX_SIZE]; 


void Usart6_Init(u32 bound);
void USART6_DMA_Rx_Init(void);
void U6Rx_PtrInit(void);
void u6_printf(char *format,...);
#endif

