#include "sys.h"
#include "usart3.h"
#include "stdio.h"
// 加入以下代码支持printf函数，无需MicroLIB
#if 1
#pragma import(__use_no_semihosting)             
// 标准库需要的支持函数                 
struct __FILE { 
    int handle; 
}; 

FILE __stdout;       
// 定义_sys_exit()以避免半主机模式    
void _sys_exit(int x) { 
    x = x; 
} 

// 重定义fputc函数（发送字符到USART3）
int fputc(int ch, FILE *f) {      
    while((USART3->SR & 0X40) == 0); // 等待发送完成
    USART3->DR = (uint8_t)ch;      
    return ch;
}
#endif 

/* 如果使能接收功能 */
#if EN_USART3_RX   
// 接收缓冲区定义
uint8_t USART3_RX_BUF[USART3_REC_LEN]; // 接收缓冲区
uint16_t USART3_RX_STA = 0;    // 接收状态标记
// bit15: 接收完成标志
// bit14: 接收到0x0D
// bit13~0: 接收的有效字节数

// USART3初始化函数
void uart3_init(uint32_t bound) {
    GPIO_InitTypeDef GPIO_InitStruct;
    USART_InitTypeDef USART_InitStruct;
    NVIC_InitTypeDef NVIC_InitStruct;

    // 使能时钟（USART3在APB1，GPIOB在APB2）
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB | RCC_APB2Periph_AFIO, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART3, ENABLE);

    // 配置USART3_TX（PB10，复用推挽输出）
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_10;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStruct);

    // 配置USART3_RX（PB11，浮空输入）
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_11;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOB, &GPIO_InitStruct);

    // 配置USART3中断优先级
    NVIC_InitStruct.NVIC_IRQChannel = USART3_IRQn;
    NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority = 2;
    NVIC_InitStruct.NVIC_IRQChannelSubPriority = 2;
    NVIC_InitStruct.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStruct);

    // USART3参数配置
    USART_InitStruct.USART_BaudRate = bound;
    USART_InitStruct.USART_WordLength = USART_WordLength_8b;
    USART_InitStruct.USART_StopBits = USART_StopBits_1;
    USART_InitStruct.USART_Parity = USART_Parity_No;
    USART_InitStruct.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStruct.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;
    USART_Init(USART3, &USART_InitStruct);

    // 使能USART3接收中断
    USART_ITConfig(USART3, USART_IT_RXNE, ENABLE);
    USART_Cmd(USART3, ENABLE);
}

// USART3中断服务函数
void USART3_IRQHandler(void) {
    uint8_t Res;
    if (USART_GetITStatus(USART3, USART_IT_RXNE) != RESET) {
        Res = USART_ReceiveData(USART3); // 读取接收数据

        if ((USART3_RX_STA & 0x8000) == 0) { // 接收未完成
            if (USART3_RX_STA & 0x4000) {    // 已收到0x0D
                if (Res != 0x0A) {
                    USART3_RX_STA = 0;       // 错误，重置
                } else {
                    USART3_RX_STA |= 0x8000; // 完成接收
                }
            } else {                         // 未收到0x0D
                if (Res == 0x0D) {
                    USART3_RX_STA |= 0x4000;
                } else {
                    USART3_RX_BUF[USART3_RX_STA & 0x3FFF] = Res;
                    USART3_RX_STA++;
                    if (USART3_RX_STA > (USART3_REC_LEN - 1)) {
                        USART3_RX_STA = 0;   // 溢出重置
                    }
                }
            }
        }
        USART_ClearITPendingBit(USART3, USART_IT_RXNE); // 清除中断标志
    }
}
#endif
