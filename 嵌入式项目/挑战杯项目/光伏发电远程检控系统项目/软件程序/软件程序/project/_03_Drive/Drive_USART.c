#include "Drive_USART.h"

uint8_t U6_TxBuff[U6_TX_SIZE];

uint8_t U3_RxBuff[U3_RX_SIZE];
uint8_t U3_TxBuff[U3_TX_SIZE];

uint8_t U4_RxBuff[UART4_RX_SIZE];

UCB_CB U3CB;

void Uart4_Init(u32 bound)//PC10-TX,PC11-RX 10串口接收中断
{
	GPIO_InitTypeDef GPIO_InitStructure;
	USART_InitTypeDef USART_InitStructure;
	NVIC_InitTypeDef NVIC_InitStructure;
	
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC,ENABLE);
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_UART4,ENABLE);

	GPIO_PinAFConfig(GPIOC,GPIO_PinSource10,GPIO_AF_UART4); 
	GPIO_PinAFConfig(GPIOC,GPIO_PinSource11,GPIO_AF_UART4); 

	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10 | GPIO_Pin_11; 
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP; 
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP; 
	GPIO_Init(GPIOC,&GPIO_InitStructure); 

	USART_InitStructure.USART_BaudRate = bound;
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;
	USART_InitStructure.USART_StopBits = USART_StopBits_1;
	USART_InitStructure.USART_Parity = USART_Parity_No;
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
	USART_InitStructure.USART_Mode = USART_Mode_Rx;	//仅接收模式
	USART_Init(UART4, &USART_InitStructure); 
	
	USART_ITConfig(UART4, USART_IT_RXNE, ENABLE);//开启接收中断
	NVIC_InitStructure.NVIC_IRQChannel = UART4_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority=1;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority =0;	
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;		
	NVIC_Init(&NVIC_InitStructure);	
	TIM4_Init(8400,100);		//10ms中断
	UART4_RX_STA=0;		//清零
	TIM4_Set(0);			//关闭定时器4
	
	USART_Cmd(UART4, ENABLE);  
}

#if 1
void Usart6_Init(u32 bound)//PC6-TX,PC7-RX 
{
	//GPIO端口设置
	GPIO_InitTypeDef GPIO_InitStructure;
	USART_InitTypeDef USART_InitStructure;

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

	USART_InitStructure.USART_BaudRate = bound;//波特率设置
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;//字长为8位数据格式
	USART_InitStructure.USART_StopBits = USART_StopBits_1;//一个停止位
	USART_InitStructure.USART_Parity = USART_Parity_No;//无奇偶校验位
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;//无硬件数据流控制
	USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;	//收发模式
	USART_Init(USART6, &USART_InitStructure); //初始化串口6
	USART_Cmd(USART6, ENABLE);  //使能串口6
}

void u6_printf(char *format,...)
{	
	uint16_t i;                                           //用于for循环
	
	va_list listdata;                                     //建立一个va_list变量listdata
	va_start(listdata,format);                            //向listdata加载...代表的不定长的参数
	vsprintf((char *)U6_TxBuff,format,listdata);          //格式化输出到缓冲区U6_TxBuff
																												// int vsprintf(char *string, char *format, va_list param);//将param 按格式format写入字符串string中
	va_end(listdata);                                     //释放listdata

	for(i=0;i<strlen((const char*)U6_TxBuff);i++){        //根据U0_TxBuff缓冲区数据量，一个字节一个字节的循环发送
		while(USART_GetFlagStatus(USART6,USART_FLAG_TXE)!=1);  //等待发送寄存器空
		USART_SendData(USART6,U6_TxBuff[i]);         //填入数据
	}
	while(USART_GetFlagStatus(USART6,USART_FLAG_TC)!=1);       //等到最后一个字节数据发送完毕，再退出u0_printf子函数,USART_FLAG_TXE是发送缓冲区空
}

#endif





#if 2
void Usart3_Init(u32 bound)//PB10-TX,PB11-RX 01串口空闲中断
{
		GPIO_InitTypeDef GPIO_InitStructure;
		USART_InitTypeDef USART_InitStructure;
		NVIC_InitTypeDef NVIC_InitStructure;
		RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB,ENABLE); //使能GPIOB时钟
		RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART3,ENABLE);//使能USART3时钟

		GPIO_PinAFConfig(GPIOB,GPIO_PinSource10,GPIO_AF_USART3); //GPIOB10复用为USART3
		GPIO_PinAFConfig(GPIOB,GPIO_PinSource11,GPIO_AF_USART3); //GPIOB11复用为USART3

		GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10 | GPIO_Pin_11; //GPIOA2与GPIOA3
		GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;//复用功能
		GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;	//速度50MHz
		GPIO_InitStructure.GPIO_OType = GPIO_OType_PP; //推挽复用输出
		GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP; //上拉
		GPIO_Init(GPIOB,&GPIO_InitStructure); //初始化PB10-TX,PB11-RX 
		

		USART_InitStructure.USART_BaudRate = bound;//波特率设置
		USART_InitStructure.USART_WordLength = USART_WordLength_8b;//字长为8位数据格式
		USART_InitStructure.USART_StopBits = USART_StopBits_1;//一个停止位
		USART_InitStructure.USART_Parity = USART_Parity_No;//无奇偶校验位
		USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;//无硬件数据流控制
		USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;	//收发模式
		USART_Init(USART3, &USART_InitStructure); //初始化串口6
		//USART_Cmd(USART3, ENABLE);  //使能串口6
		//USART_ClearFlag(USART3, USART_FLAG_TC);
#if EN_USART3_RX
	
		USART_ITConfig(USART3, USART_IT_IDLE, ENABLE);//开启空闲中断

		NVIC_InitStructure.NVIC_IRQChannel = USART3_IRQn;//串口6中断通道
		NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority=0;//抢占优先级3
		NVIC_InitStructure.NVIC_IRQChannelSubPriority =1;		//子优先级3
		NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;			//IRQ通道使能
		NVIC_Init(&NVIC_InitStructure);	//根据指定的参数初始化VIC寄存器
#endif

		USART3_DMA_Rx_Init();
		U3Rx_PtrInit();
		U3Tx_PtrInit();
		USART_Cmd(USART3, ENABLE);  //使能串口3
}


void USART3_DMA_Rx_Init(void)//02dma发送完成中断
{
		DMA_InitTypeDef  DMA_InitStructure;
		NVIC_InitTypeDef NVIC_InitStructure;
		
		RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA1 , ENABLE);					//DMA1时钟使能

		DMA_DeInit(DMA1_Stream1);
		while (DMA_GetCmdStatus(DMA1_Stream1) != DISABLE);						//等待DMA可配置  
		DMA_InitStructure.DMA_Channel = DMA_Channel_4;  						//通道选择
		DMA_InitStructure.DMA_PeripheralBaseAddr = (uint32_t)&USART3->DR;		//DMA外设地址
		DMA_InitStructure.DMA_Memory0BaseAddr = (uint32_t)U3_RxBuff;	//接收缓存指针
		DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralToMemory ;				//DMA传输方向：外设到存储器模式：外设--->内存
		DMA_InitStructure.DMA_BufferSize = U3_RX_MAX+1;		//缓冲大小 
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
		DMA_Init(DMA1_Stream1 , &DMA_InitStructure);							
		DMA_Cmd(DMA1_Stream1 , ENABLE);  										//开启DMA传输
		USART_DMACmd(USART3 ,USART_DMAReq_Rx,ENABLE); 

		DMA_DeInit(DMA1_Stream3);
		while (DMA_GetCmdStatus(DMA1_Stream3) != DISABLE);						//等待DMA可配置  
		DMA_InitStructure.DMA_Channel = DMA_Channel_4;  						//通道选择
		DMA_InitStructure.DMA_PeripheralBaseAddr = (uint32_t)&USART3->DR;		//DMA外设地址
		DMA_InitStructure.DMA_Memory0BaseAddr = (uint32_t)U3_TxBuff;	//接收缓存指针
		DMA_InitStructure.DMA_DIR = DMA_DIR_MemoryToPeripheral ;				//DMA传输方向：存储器模式到外设
		DMA_InitStructure.DMA_BufferSize = 0;		//缓冲大小 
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
		DMA_Init(DMA1_Stream3 , &DMA_InitStructure);							
		DMA_Cmd(DMA1_Stream3 , DISABLE);  										//开启DMA传输
		USART_DMACmd(USART3 ,USART_DMAReq_Tx,ENABLE); 
		
		DMA_ClearFlag(DMA1_Stream3,DMA_IT_TC);
		DMA_ITConfig(DMA1_Stream3,DMA_IT_TC,ENABLE);
				 
		NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;
		NVIC_InitStructure.NVIC_IRQChannelSubPriority = 2;
		NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
		NVIC_InitStructure.NVIC_IRQChannel = DMA1_Stream3_IRQn;
		NVIC_Init(&NVIC_InitStructure);  
	
}

void U3Rx_PtrInit()//接收地址初始化
{
		U3CB.pURxDataIN = &U3CB.URxDataPtr[0];
		U3CB.pURxDataOUT = &U3CB.URxDataPtr[0];
		U3CB.pURxDataEND = &U3CB.URxDataPtr[NUM-1];
		U3CB.pURxDataIN->pu8Start = U3_RxBuff;
		U3CB.URxCounter = 0;
}

void U3Tx_PtrInit(void)//发送地址初始化
{
		U3CB.pUTxDataIN = &U3CB.UTxDataPtr[0];           //IN指针指向SE指针对结构体数组的0号成员 
		U3CB.pUTxDataOUT = &U3CB.UTxDataPtr[0];	        //OUT指针指向SE指针对结构体数组的0号成员
		U3CB.pUTxDataEND = &U3CB.UTxDataPtr[NUM-1];      //END指针指向SE指针对结构体数组的最后一个成员
		U3CB.pUTxDataIN->pu8Start = U3_TxBuff;              //使用IN指针指向的SE指针对中的S指针标记第一次接收的起始位置
		U3CB.UTxCounter = 0;                            //累计发送数量清零                      
		U3CB.UTxState = 0;                              //发送状态设置为空闲
}

void u3_printf(char *format,...)
{	
		uint16_t i;                                           //用于for循环
		
		va_list listdata;                                     //建立一个va_list变量listdata
		va_start(listdata,format);                            //向listdata加载...代表的不定长的参数
		vsprintf((char *)U3_TxBuff,format,listdata);          //格式化输出到缓冲区U0_TxBuff
																													// int vsprintf(char *string, char *format, va_list param);//将param 按格式format写入字符串string中
		va_end(listdata);                                     //释放listdata

		for(i=0;i<strlen((const char*)U3_TxBuff);i++){        //根据U0_TxBuff缓冲区数据量，一个字节一个字节的循环发送
			while(USART_GetFlagStatus(USART3,USART_FLAG_TXE)!=1);  //等待发送寄存器空
			USART_SendData(USART3,U3_TxBuff[i]);         //填入数据
		}
		while(USART_GetFlagStatus(USART3,USART_FLAG_TC)!=1);       //等到最后一个字节数据发送完毕，再退出u0_printf子函数,USART_FLAG_TXE是发送缓冲区空
}


void USART3_SendData(uint16_t datalen,uint8_t *U3_TxData)
{
		u16 i;
		for(i=0;i<datalen;i++){        //根据U0_TxBuff缓冲区数据量，一个字节一个字节的循环发送
		while(USART_GetFlagStatus(USART3,USART_FLAG_TXE)!=1);  //等待发送寄存器空
		USART_SendData(USART3,U3_TxData[i]);         //填入数据
		}
		while(USART_GetFlagStatus(USART3,USART_FLAG_TC)!=1); 
}
#endif

void u3_sdata(uint8_t *data, uint16_t data_len)
{	
		if(U3_TX_SIZE - U3CB.UTxCounter >= data_len){                //计算缓冲器内空余位置内否存放本次发送的数据量，能够存放进入if
			U3CB.pUTxDataIN->pu8Start = &U3_TxBuff[U3CB.UTxCounter];     //标记起始位置
		}else{                                                       //计算缓冲器内空余位置内否存放本次发送的数据量，不够存放进入else
			U3CB.UTxCounter = 0;                                     //不够存放缓冲器回卷，累计发送数量清零
			U3CB.pUTxDataIN->pu8Start = U3_TxBuff;                       //不够存放缓冲器回卷，起始位置回到数组缓冲器起始位置
		}
		memcpy(U3CB.pUTxDataIN->pu8Start,data,data_len);                 //从起始位置开始拷贝本次要发送的数据
		U3CB.UTxCounter += data_len;                                 //累计发送数量累计本次发送的数据量
		U3CB.pUTxDataIN->pu8End = &U3_TxBuff[U3CB.UTxCounter-1];         //标记结束位置
		
		U3CB.pUTxDataIN++;                                            //IN指针下移
		if(U3CB.pUTxDataIN == U3CB.pUTxDataEND){                       //如果IN指针下移到END标记到结尾，进入if
			U3CB.pUTxDataIN = &U3CB.UTxDataPtr[0];                    //IN指针返回起始位置
		}
}

