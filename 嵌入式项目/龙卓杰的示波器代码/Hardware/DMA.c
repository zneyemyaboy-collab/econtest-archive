#include "stm32f10x.h"
#include "DMA.h"

void MYDMA1_Config(DMA_Channel_TypeDef* DMA_CHx,u32 cpar,u32 cmar,u16 cndtr)
{
	RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA1,ENABLE);//开启DMA的时钟
	
	DMA_InitTypeDef DMA_InitStructure;
	NVIC_InitTypeDef NVIC_InitStructure;
	
	DMA_DeInit(DMA_CHx);//DMA1的通道1恢复缺省配置
	DMA_InitStructure.DMA_BufferSize=cndtr;//DMA通道的DMA缓存的大小
	DMA_InitStructure.DMA_DIR=DMA_DIR_PeripheralSRC;//数据传输方向由外设到内存
	DMA_InitStructure.DMA_M2M=DMA_M2M_Disable;//禁用内存到内存的传输
	DMA_InitStructure.DMA_MemoryBaseAddr=cmar;//DMA内存基地址
	DMA_InitStructure.DMA_MemoryDataSize=DMA_MemoryDataSize_HalfWord;//数据宽度为16位，半字
	DMA_InitStructure.DMA_MemoryInc=DMA_MemoryInc_Enable;//内存地址寄存器递增
	DMA_InitStructure.DMA_Mode=DMA_Mode_Circular;//循环模式
	DMA_InitStructure.DMA_PeripheralBaseAddr=cpar;//DMA外设ADC基地址
	DMA_InitStructure.DMA_PeripheralDataSize=DMA_PeripheralDataSize_HalfWord;//半字
	DMA_InitStructure.DMA_PeripheralInc=DMA_PeripheralInc_Disable;//外设地址寄存器不变
	DMA_InitStructure.DMA_Priority=DMA_Priority_High;//优先级给高
	DMA_Init(DMA_CHx,&DMA_InitStructure);
	
	DMA_ITConfig(DMA1_Channel1,DMA1_IT_TC1,ENABLE);//使能DMA传输中断	配置DMA1的第一个通道，DMA1_IT_TC1DMA传输完成中断，DMA完成指定的数据传输任务是触发中断

	//当需要触发中断的时候就需要配置NVIC
	NVIC_InitStructure.NVIC_IRQChannel=DMA1_Channel1_IRQn;///中断通道为DMA1的第一个通道
	NVIC_InitStructure.NVIC_IRQChannelCmd=ENABLE;//使能中断通道
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority=0;//抢占优先级为0
	NVIC_InitStructure.NVIC_IRQChannelSubPriority=0;//子优先级为0
	NVIC_Init(&NVIC_InitStructure);
	
	DMA_Cmd(DMA1_Channel1,ENABLE);//使能DMA通道
}








u16  DAC1_DMA1_Buff[DAC1_DMA1_LENTH] = {0};		

#define SEND_BUF_SIZE 104	//发送数据长度,最好等于sizeof(TEXT_TO_SEND)+2的整数倍.

u16 SendBuff[SEND_BUF_SIZE]={0};//发送数据数组的长度为104，初始化成0
//四个波形对应数组的点数
u16 tri_buff[104]={79 ,157 ,236 ,315 ,394 ,473 ,551 ,630 ,709 ,787 ,866 ,945 ,1024 ,1102 ,1181 ,1260 ,1339 ,1418 ,1496 ,1575 ,1654 ,1733 ,1811 ,1890 ,1969 ,2048 ,2126 ,2205 ,2284 ,2363 ,2441 ,2520 ,2599 ,2678 ,2756 ,2835 ,2914 ,2993 ,3071 ,3150 ,3229 ,3308 ,3386 ,3465 ,3544 ,3623 ,3701 ,3780 ,3859 ,3938 ,4016 ,4095 ,4016 ,3937 ,3859 ,3780 ,3701 ,3623 ,3544 ,3465 ,3386 ,3308 ,3229 ,3150 ,3071 ,2993 ,2914 ,2835 ,2756 ,2677 ,2599 ,2520 ,2441 ,2363 ,2284 ,2205 ,2126 ,2048 ,1969 ,1890 ,1811 ,1733 ,1654 ,1575 ,1496 ,1418 ,1339 ,1260 ,1181 ,1102 ,1024 ,945 ,866 ,787 ,709 ,630 ,551 ,473 ,394 ,315 ,236 ,158 ,79 ,0 };
u16 squ_buff[104]={4095 ,4095 ,4095 ,4095 ,4095 ,4095 ,4095 ,4095 ,4095 ,4095 ,4095 ,4095 ,4095 ,4095 ,4095 ,4095 ,4095 ,4095 ,4095 ,4095 ,4095 ,4095 ,4095 ,4095 ,4095 ,4095 ,4095 ,4095 ,4095 ,4095 ,4095 ,4095 ,4095 ,4095 ,4095 ,4095 ,4095 ,4095 ,4095 ,4095 ,4095 ,4095 ,4095 ,4095 ,4095 ,4095 ,4095 ,4095 ,4095 ,4095 ,4095 ,4095 ,0 ,0 ,0 ,0 ,0 ,0 ,0 ,0 ,0 ,0 ,0 ,0 ,0 ,0 ,0 ,0 ,0 ,0 ,0 ,0 ,0 ,0 ,0 ,0 ,0 ,0 ,0 ,0 ,0 ,0 ,0 ,0 ,0 ,0 ,0 ,0 ,0 ,0 ,0 ,0 ,0 ,0 ,0 ,0 ,0 ,0 ,0 ,0 ,0 ,0 ,0 ,0 };
u16 sin_buff[104]={2171 ,2294 ,2417 ,2537 ,2657 ,2774 ,2888 ,2999 ,3107 ,3211 ,3310 ,3405 ,3495 ,3580 ,3659 ,3733 ,3800 ,3860 ,3915 ,3962 ,4002 ,4036 ,4061 ,4080 ,4091 ,4095 ,4091 ,4080 ,4061 ,4036 ,4002 ,3962 ,3915 ,3860 ,3800 ,3733 ,3659 ,3580 ,3495 ,3405 ,3310 ,3211 ,3107 ,2999 ,2888 ,2774 ,2657 ,2537 ,2417 ,2294 ,2171 ,2047 ,1924 ,1801 ,1678 ,1558 ,1438 ,1321 ,1207 ,1096 ,988 ,884 ,785 ,690 ,600 ,515 ,436 ,362 ,295 ,235 ,180 ,133 ,93 ,59 ,34 ,15 ,4 ,0 ,4 ,15 ,34 ,59 ,93 ,133 ,180 ,235 ,295 ,362 ,436 ,515 ,600 ,690 ,785 ,884 ,988 ,1096 ,1207 ,1321 ,1438 ,1558 ,1678 ,1801 ,1924 ,2048 };
u16 saw_buff[104]={39 ,79 ,118 ,158 ,197 ,236 ,276 ,315 ,354 ,394 ,433 ,473 ,512 ,551 ,591 ,630 ,669 ,709 ,748 ,788 ,827 ,866 ,906 ,945 ,984 ,1024 ,1063 ,1103 ,1142 ,1181 ,1221 ,1260 ,1299 ,1339 ,1378 ,1418 ,1457 ,1496 ,1536 ,1575 ,1614 ,1654 ,1693 ,1733 ,1772 ,1811 ,1851 ,1890 ,1929 ,1969 ,2008 ,2048 ,2087 ,2126 ,2166 ,2205 ,2244 ,2284 ,2323 ,2363 ,2402 ,2441 ,2481 ,2520 ,2559 ,2599 ,2638 ,2678 ,2717 ,2756 ,2796 ,2835 ,2874 ,2914 ,2953 ,2993 ,3032 ,3071 ,3111 ,3150 ,3189 ,3229 ,3268 ,3308 ,3347 ,3386 ,3426 ,3465 ,3504 ,3544 ,3583 ,3623 ,3662 ,3701 ,3741 ,3780 ,3819 ,3859 ,3898 ,3938 ,3977 ,4016 ,4056 ,4095 };

//u16 tri_buff[104];
//u16 squ_buff[104];
//u16 sin_buff[104];
//u16 saw_buff[104];

 u32 freq_dac=1000,freq_dds=1000;
 float Vpp=1;
 u8 dac_keep=3,flag_M=0;
 u16 x,zhanqb;
	
/**----------------------------------------------------------------------------
* @ 函数名 : DAC1_BUFF_Reload
* @ 说  明 : DAC输出频率更改 
* @ 传入值 : None
* @ 返回值 : None
------------------------------------------------------------------------------*/
void DAC1_DMA1_Reload(u32 speed)
{	 
	u16 speed0 = 1;
	TIM_TimeBaseInitTypeDef    TIM_TimeBaseStructure; 
	if(speed == 0) return; //速度值为0直接结束
	if(speed > 0xffff)  //速度大于65535，队速度拆分
	{
		speed0 = speed/0xffff;//表示需要分成多少个周期来完成传输
		speed = speed%0xffff; //余数，表示最后一个周期的长度
	}
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM4, ENABLE);
	TIM_TimeBaseStructInit(&TIM_TimeBaseStructure); 
	TIM_TimeBaseStructure.TIM_Period = speed;          
	TIM_TimeBaseStructure.TIM_Prescaler = speed0;       
	TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;    
	TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;  
	TIM_TimeBaseInit(TIM4, &TIM_TimeBaseStructure); 
	TIM_SelectOutputTrigger(TIM4, TIM_TRGOSource_Update);  
	TIM_Cmd(TIM4, ENABLE);
}
	
/**----------------------------------------------------------------------------
* @ 函数名 : DAC1_DMA1_Init
* @ 说  明 : DAC_DMA模式输出初始化
* @ 传入值 : None
* @ 返回值 : None
------------------------------------------------------------------------------*/
void DAC1_DMA1_Init(void)
{
	DMA_InitTypeDef 	  DMA_InitStructure;   
	GPIO_InitTypeDef GPIO_InitStructure;
	DAC_InitTypeDef DAC_InitType;
	
	/* DMA配置 ------------------------------------*/ 
	RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA2,ENABLE);//DMA2时钟使能 
	DMA_DeInit(DMA2_Channel3);

	DMA_InitStructure.DMA_BufferSize=SEND_BUF_SIZE;//数据传输量
	DMA_InitStructure.DMA_DIR=DMA_DIR_PeripheralDST;//方向由存储器到外设
	DMA_InitStructure.DMA_M2M=DMA_M2M_Disable;//禁止内存到内存
	DMA_InitStructure.DMA_MemoryBaseAddr=(u32)SendBuff;
	DMA_InitStructure.DMA_MemoryDataSize=DMA_MemoryDataSize_HalfWord;
	DMA_InitStructure.DMA_MemoryInc=DMA_MemoryInc_Enable;//内存地址自增
	DMA_InitStructure.DMA_Mode=DMA_Mode_Circular;//循环模式
	DMA_InitStructure.DMA_PeripheralBaseAddr=(u32)&DAC ->DHR12R1;//外设地址
	DMA_InitStructure.DMA_PeripheralDataSize=DMA_PeripheralDataSize_HalfWord;//半字
	DMA_InitStructure.DMA_PeripheralInc=DMA_PeripheralInc_Disable;//外设地址不自增
	DMA_InitStructure.DMA_Priority=DMA_Priority_High;//中等优先级
	DMA_Init(DMA2_Channel3,&DMA_InitStructure);
	
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA,ENABLE);
	GPIO_InitStructure.GPIO_Mode=GPIO_Mode_AIN;
	GPIO_InitStructure.GPIO_Pin=GPIO_Pin_4;
	GPIO_InitStructure.GPIO_Speed=GPIO_Speed_50MHz;
	GPIO_Init(GPIOA,&GPIO_InitStructure);
	
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_DAC,ENABLE);
	DAC_InitType.DAC_LFSRUnmask_TriangleAmplitude=DAC_LFSRUnmask_Bit0;
	DAC_InitType.DAC_OutputBuffer=DAC_OutputBuffer_Disable;//输出缓存关闭
	DAC_InitType.DAC_Trigger=DAC_Trigger_T4_TRGO;
	DAC_InitType.DAC_WaveGeneration=DAC_WaveGeneration_None;//不使用波形生成功能

	
	
	DAC_DMACmd(DAC_Channel_1,ENABLE);  
	DMA_Cmd(DMA2_Channel3,ENABLE);
	
//	DAC1_DMA1_Reload(freq_dac);
}


/**----------------------------------------------------------------------------
* @ 函数名 : DAC1_BUFF_Reload
* @ 说  明 : DAC输出波形更改 
* @ 传入值 : None
* @ 返回值 : None
------------------------------------------------------------------------------*/
void DAC1_BUFF_Reload(void)
{
	u8 a1;
	if(flag_M==0)
	switch(dac_keep)//dac_keep是输出波形类型标志
	{
		case(0):
		for(a1=0;a1<SEND_BUF_SIZE;a1++) SendBuff[a1]=0;
		break;
		case(1):
		for(a1=0;a1<SEND_BUF_SIZE;a1++) SendBuff[a1]=Vpp*sin_buff[a1];
		break;
		case(2):
		for(a1=0;a1<SEND_BUF_SIZE;a1++) SendBuff[a1]=Vpp*tri_buff[a1];
		break;
		case(3):
		for(a1=0;a1<SEND_BUF_SIZE;a1++) SendBuff[a1]=Vpp*saw_buff[a1];
		break;
		case(4):
		for(a1=0;a1<SEND_BUF_SIZE;a1++) SendBuff[a1]=Vpp*squ_buff[a1];
		break;
		default:
		break;
	}
	else
	switch(dac_keep)//dac_keep是输出波形类型标志
	{
		case(0):
		for(a1=0;a1<SEND_BUF_SIZE;a1++) SendBuff[a1]=0;
		break;
		case(1):
		for(a1=0;a1<SEND_BUF_SIZE;a1++) SendBuff[a1]=Vpp*sin_buff[((10*a1)%104)];
		break;
		case(2):
		for(a1=0;a1<SEND_BUF_SIZE;a1++) SendBuff[a1]=Vpp*tri_buff[(10*a1)%104];
		break;
		case(3):
		for(a1=0;a1<SEND_BUF_SIZE;a1++) SendBuff[a1]=Vpp*saw_buff[(10*a1)%104];
		break;
		case(4):
		for(a1=0;a1<SEND_BUF_SIZE;a1++) SendBuff[a1]=Vpp*squ_buff[(10*a1)%104];
		break;
		default:
		break;
	}
}

/**----------------------------------------------------------------------------
* @ 函数名 : f_set
* @ 说  明 : DAC重装载值转频率
* @ 传入值 : flag、高频输出模式（1：开  0：关）
* @ 返回值 : None
------------------------------------------------------------------------------*/
void f_set(u8 flag)
{
	switch(flag)
	{
		case(0):
			if(freq_dac<3)            {freq_dac=      3;freq_dds= 100000 ;}
			else if(freq_dac<11)      {freq_dac=     11;freq_dds=  33333 ;}
			else if(freq_dac<39)      {freq_dac=     39;freq_dds=  10000 ;}
			else if(freq_dac<120)     {freq_dac=    120;freq_dds=   3333 ;}
			else if(freq_dac<400)     {freq_dac=    400;freq_dds=   1000 ;}
			else if(freq_dac<1200)    {freq_dac=   1200;freq_dds=    333 ;}
			else if(freq_dac<4000)    {freq_dac=   4000;freq_dds=    100 ;}
			else if(freq_dac<12000)   {freq_dac=  12000;freq_dds=     33 ;}
			else if(freq_dac<40000)   {freq_dac=  40000;freq_dds=     10 ;}
		break;
		case(1):
			if(freq_dac >  40000)     {freq_dac=  40000;freq_dds=     10 ;}
			else if(freq_dac>12000)   {freq_dac=  12000;freq_dds=     33 ;}
			else if(freq_dac>4000)    {freq_dac=   4000;freq_dds=    100 ;}
			else if(freq_dac>1200)    {freq_dac=   1200;freq_dds=    333 ;}
			else if(freq_dac>400)     {freq_dac=    400;freq_dds=   1000 ;}
			else if(freq_dac>120)     {freq_dac=    120;freq_dds=   3333 ;}
			else if(freq_dac>39)      {freq_dac=     39;freq_dds=  10000 ;}
			else if(freq_dac>11)      {freq_dac=     11;freq_dds=  33333 ;}
			else if(freq_dac>3)       {freq_dac=      3;freq_dds= 100000 ;}
		break;
	}
	DAC1_DMA1_Reload(freq_dac);//根据新的freq_dac的值重新加载DAC1的DMA传输速度
//	OS_Num_Show(536,350,16,1, flag_M==0?freq_dds:freq_dds*10,"freq_dds:%.0fHz     ");
}

/**----------------------------------------------------------------------------
* @ 函数名 : f_set2
* @ 说  明 : 频率转DAC重装载值
* @ 传入值 : None
* @ 返回值 : None
------------------------------------------------------------------------------*/
void f_set2(void)
{
	if(freq_dds>100000)		freq_dds=100000;
	if(freq_dds<10)			freq_dds=10;
	
	if(freq_dds<10000) freq_dac = 400000/freq_dds;
	else if(freq_dds<15000)	{freq_dac=39;freq_dds= 10000 ;}
	else if(freq_dds<22500)	{freq_dac=19;freq_dds= 20000 ;}
	else if(freq_dds<29000)	{freq_dac=15;freq_dds= 25000 ;}
	else if(freq_dds<37000)	{freq_dac=11;freq_dds= 33333 ;}
	else if(freq_dds<45000)	{freq_dac=9;freq_dds= 40000 ;}
	else if(freq_dds<54000)	{freq_dac=7;freq_dds= 50000 ;}
	else if(freq_dds<62000)	{freq_dac=6;freq_dds= 57800 ;}
	else if(freq_dds<72000)	{freq_dac=5;freq_dds= 66667 ;}
	else if(freq_dds<90000)	{freq_dac=4;freq_dds= 80640 ;}
	else {freq_dac=3;freq_dds= 100000 ;}
	
	DAC1_DMA1_Reload(freq_dac);
//	OS_Num_Show(536,350,16,1, flag_M==0?freq_dds:freq_dds*10,"freq_dds:%.0fHz     ");
}


 
/*******************************(C) COPYRIGHT 2016 Wind（谢玉伸）*********************************/







