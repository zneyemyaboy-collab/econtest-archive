#include "Drive_USART.h"

uint8_t U6_RxBuff[U6_RX_SIZE];
uint8_t U6_TxBuff[U6_TX_SIZE];

UCB_CB U6CB;


void Usart6_Init(u32 bound)//PC6,PC7
{
	//GPIO端口设置
	GPIO_InitTypeDef GPIO_InitStructure;
	USART_InitTypeDef USART_InitStructure;
	NVIC_InitTypeDef NVIC_InitStructure;
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC,ENABLE); //使能GPIOA时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART6,ENABLE);//使能USART6时钟

	GPIO_PinAFConfig(GPIOC,GPIO_PinSource6,GPIO_AF_USART6); //GPIOA2复用为USART6
	GPIO_PinAFConfig(GPIOC,GPIO_PinSource7,GPIO_AF_USART6); //GPIOA3复用为USART6
	//USART6端口配置
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6 | GPIO_Pin_7; //GPIOA2与GPIOA3
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;//复用功能
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;	//速度50MHz
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP; //推挽复用输出
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP; //上拉
	GPIO_Init(GPIOC,&GPIO_InitStructure); //初始化PA9，PA10
//	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_7;
//	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN;
//	GPIO_Init(GPIOA,&GPIO_InitStructure); 
	
	//USART6 初始化设置
	USART_InitStructure.USART_BaudRate = bound;//波特率设置
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;//字长为8位数据格式
	USART_InitStructure.USART_StopBits = USART_StopBits_1;//一个停止位
	USART_InitStructure.USART_Parity = USART_Parity_No;//无奇偶校验位
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;//无硬件数据流控制
	USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;	//收发模式
	USART_Init(USART6, &USART_InitStructure); //初始化串口6
	//USART_Cmd(USART6, ENABLE);  //使能串口6
	//USART_ClearFlag(USART6, USART_FLAG_TC);
#if EN_USART6_RX
	
	USART_ITConfig(USART6, USART_IT_IDLE, ENABLE);//开启空闲中断
	//Usart1 NVIC 配置
	NVIC_InitStructure.NVIC_IRQChannel = USART6_IRQn;//串口6中断通道
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority=0;//抢占优先级3
	NVIC_InitStructure.NVIC_IRQChannelSubPriority =0;		//子优先级3
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;			//IRQ通道使能
	NVIC_Init(&NVIC_InitStructure);	//根据指定的参数初始化VIC寄存器
#endif

	USART6_DMA_Rx_Init();
	U6Rx_PtrInit();
	USART_Cmd(USART6, ENABLE);  //使能串口6
}

void USART6_DMA_Rx_Init(void)
{
	DMA_InitTypeDef  DMA_InitStructure;
 
	
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA2 , ENABLE);					//DMA2时钟使能
	DMA_DeInit(DMA2_Stream1);
	while (DMA_GetCmdStatus(DMA2_Stream1) != DISABLE);						//等待DMA可配置  
	DMA_InitStructure.DMA_Channel = DMA_Channel_5;  						//通道选择
	DMA_InitStructure.DMA_PeripheralBaseAddr = (uint32_t)&USART6->DR;		//DMA外设地址
	DMA_InitStructure.DMA_Memory0BaseAddr = (uint32_t)U6_RxBuff;	//接收缓存指针
	DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralToMemory ;				//DMA传输方向：外设到存储器模式：外设--->内存
	DMA_InitStructure.DMA_BufferSize = U6_RX_MAX+1;		//缓冲大小 
	DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;		//外设非增量模式
	DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;					//存储器增量模式
	DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte;	//外设数据长度:8位
	DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_Byte;			//存储器数据长度:8位
	DMA_InitStructure.DMA_Mode = DMA_Mode_Normal;							//使用普通模式 
	DMA_InitStructure.DMA_Priority = DMA_Priority_Medium;					//中等优先级 DMA_Priority_VeryHigh
	DMA_InitStructure.DMA_FIFOMode = DMA_FIFOMode_Disable;         
	DMA_InitStructure.DMA_FIFOThreshold = DMA_FIFOThreshold_Full;
	DMA_InitStructure.DMA_MemoryBurst = DMA_MemoryBurst_Single;				//存储器突发单次传输
	DMA_InitStructure.DMA_PeripheralBurst = DMA_PeripheralBurst_Single;		//外设突发单次传输
	DMA_Init(DMA2_Stream1 , &DMA_InitStructure);							
	DMA_Cmd(DMA2_Stream1 , ENABLE);  										//开启DMA传输
	USART_DMACmd(USART6 ,USART_DMAReq_Rx,ENABLE); 
}

void U6Rx_PtrInit()//地址初始化
{
	U6CB.pURxDataIN = &U6CB.URxDataPtr[0];
	U6CB.pURxDataOUT = &U6CB.URxDataPtr[0];
	U6CB.pURxDataEND = &U6CB.URxDataPtr[NUM-1];
	U6CB.pURxDataIN->pu8Start = U6_RxBuff;
	U6CB.URxCounter = 0;
}
uint8_t clear = 0; 
void USART6_IRQHandler(void)
{
	uint16_t datalen;
	 
	if (USART_GetITStatus(USART6 , USART_IT_IDLE) != RESET)
	{		
		
		USART_ClearITPendingBit(USART6 , USART_IT_IDLE);	//必须先清除总线空闲中断标识，然后读一下数据寄存器，DMA接收才会正确（先读SR，然后读DR才能清除空闲中断标识）注意：这句必须要，否则不能够清除中断标志位。
		USART_ReceiveData(USART6);					//必须先清除总线空闲中断标识，然后读一下数据寄存器，DMA接收才会正确（先读SR，然后读DR才能清除空闲中断标识）注意：这句必须要，否则不能够清除中断标志位。
	
		datalen = (U6_RX_MAX+1)-DMA_GetCurrDataCounter(DMA2_Stream1);
		
		if(datalen >63)
		{

//			if(clear ==0)
//				clear = 1;
//			else
//				clear= 0;		
			if(datalen == 133)
				clear= 0;
			else if(datalen==128)
				clear = 1;
			else if(datalen==64)
				clear = 1;
			else if(clear ==0)
				clear = 1;
			else
				clear = 0;
		}
//		u6_printf("clear:%d\r\n",clear);
//		u6_printf("datalen:%d\r\n",datalen);
		if(clear == 0&&datalen!=0)
		{	
//			if(datalen<140)
//			{
						//Datalen = datalen;
						U6CB.URxCounter += (U6_RX_MAX+1)-DMA_GetCurrDataCounter(DMA2_Stream1);
						U6CB.pURxDataIN->pu8End = &U6_RxBuff[U6CB.URxCounter-1];
						//u6_printf("\r\nDATAlen:%x\r\n",datalen);
						//u6_printf("ptrIN:%x\r\n",U6CB.pURxDataIN);
						U6CB.pURxDataIN++;
						if(U6CB.pURxDataIN == U6CB.pURxDataEND)//尽头
						{
								U6CB.pURxDataIN = &U6CB.URxDataPtr[0];
						}
						if((U6_RX_SIZE-U6CB.URxCounter)>=U6_RX_MAX)//最大接收数据 - 已接收的数据 >=一次dma传输数据大小
						{
								U6CB.pURxDataIN->pu8Start = &U6_RxBuff[U6CB.URxCounter];
						}
						else//剩余的空间不够一次传输
						{
								U6CB.pURxDataIN->pu8Start = U6_RxBuff;
								U6CB.URxCounter = 0;
						}
			//}
			

			
			DMA_Cmd(DMA2_Stream1 , DISABLE);
			DMA_ClearFlag(DMA2_Stream1 , DMA_FLAG_TCIF1 | DMA_FLAG_FEIF1 | DMA_FLAG_DMEIF1 | DMA_FLAG_TEIF1 | DMA_FLAG_HTIF1);
			DMA_SetCurrDataCounter(DMA2_Stream1 , U6_RX_MAX+1);//重新设缓冲大小
			DMA2_Stream1->M0AR = (uint32_t)(U6CB.pURxDataIN->pu8Start);//从对应U6_RxBuff地址开始
			DMA_Cmd(DMA2_Stream1 , ENABLE);
		
		}
	
		 

	}
	
} 


void u6_printf(char *format,...)
{	
	uint16_t i;                                           //用于for循环
	
	va_list listdata;                                     //建立一个va_list变量listdata
	va_start(listdata,format);                            //向listdata加载...代表的不定长的参数
	vsprintf((char *)U6_TxBuff,format,listdata);          //格式化输出到缓冲区U0_TxBuff
																												// int vsprintf(char *string, char *format, va_list param);//将param 按格式format写入字符串string中
	va_end(listdata);                                     //释放listdata

	for(i=0;i<strlen((const char*)U6_TxBuff);i++){        //根据U0_TxBuff缓冲区数据量，一个字节一个字节的循环发送
		while(USART_GetFlagStatus(USART6,USART_FLAG_TXE)!=1);  //等待发送寄存器空
		USART_SendData(USART6,U6_TxBuff[i]);         //填入数据
	}
	while(USART_GetFlagStatus(USART6,USART_FLAG_TC)!=1);       //等到最后一个字节数据发送完毕，再退出u0_printf子函数,USART_FLAG_TXE是发送缓冲区空
}

















