#ifndef __DRIVE_USART_H
#define __DRIVE_USART_H

#include "User_header.h"
#include "stdint.h"
#include "stdarg.h"
#include "stdio.h"
#include "string.h"

#define U6_TX_SIZE 2048//接收总最大数据

#define U3_RX_SIZE 2048
#define U3_TX_SIZE 2048
#define U3_RX_MAX 500

#define UART4_RX_SIZE		1024	//接收总最大数据字节数

#define NUM 10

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
	
			uint16_t UTxState;                  //0:发送空闲  1：忙碌
			uint16_t UTxCounter;
			UCB_URxBuffptr UTxDataPtr[NUM];
			UCB_URxBuffptr *pUTxDataIN;
			UCB_URxBuffptr *pUTxDataOUT;
			UCB_URxBuffptr *pUTxDataEND;
}UCB_CB;		//串口控制结构体


extern UCB_CB  U6CB; 

extern UCB_CB  U3CB;
extern uint8_t U3_RxBuff[U3_RX_SIZE]; 
extern uint32_t Datalen2;

extern u16 UART4_RX_STA;
extern uint8_t U4_RxBuff[UART4_RX_SIZE];

void Usart6_Init(u32 bound);
void USART6_DMA_Rx_Init(void);
void U6Rx_PtrInit(void);
void u6_printf(char *format,...);

void Usart3_Init(u32 bound);
void USART3_DMA_Rx_Init(void);
void U3Rx_PtrInit(void);
void U3Tx_PtrInit(void);
void u3_printf(char *format,...);
void USART3_SendData(uint16_t datalen,uint8_t *U3_TxData);
void u3_sdata(uint8_t *data, uint16_t data_len);

void Uart4_Init(u32 bound);
#endif

