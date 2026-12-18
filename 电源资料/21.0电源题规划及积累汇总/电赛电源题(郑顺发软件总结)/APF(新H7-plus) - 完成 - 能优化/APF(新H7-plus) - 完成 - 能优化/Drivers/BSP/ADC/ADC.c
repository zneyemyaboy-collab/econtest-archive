/************************************************
STM32H743 裸机开发
          HAL库版本
作者：ZhouA  VERSION 1.0
************************************************/
#include "adc.h"

 /*************************************************ADC单通道采集****************************************************/
ADC_HandleTypeDef hadc;
ADC_ChannelConfTypeDef sConfig;

/******************************************************************************
			函数说明：ADC初始化函数
			入口数据：无
			返回值：  无
 *****************************************************************************/
void adc_init(void)
{
    GPIO_InitTypeDef gpio_init_struct;
	
    // 使能ADC1时钟 
    __HAL_RCC_ADC12_CLK_ENABLE();

    // 开启GPIOA时钟 
    __HAL_RCC_GPIOC_CLK_ENABLE();

    // 设置ADC时钟源 
    __HAL_RCC_ADC_CONFIG(RCC_ADCCLKSOURCE_CLKP);

    // 配置GPIO为模拟输入 
    gpio_init_struct.Pin =  GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_5 |GPIO_PIN_4; 
    gpio_init_struct.Mode = GPIO_MODE_ANALOG;                                 // 模拟 
    gpio_init_struct.Pull = GPIO_NOPULL;                                      // 不带上下拉 
    gpio_init_struct.Speed = GPIO_SPEED_FREQ_HIGH;                            // 设置GPIO速度 
    HAL_GPIO_Init(GPIOC, &gpio_init_struct);

    /* ADC初始化 */
    hadc.Instance = ADC1;
    hadc.Init.ClockPrescaler = ADC_CLOCK_ASYNC_DIV2;                 // 分频，ADCCLK=PER_CK/2=64/2=32MHZ 
    hadc.Init.Resolution = ADC_RESOLUTION_16B;                       // 16位模式 
    hadc.Init.ScanConvMode = DISABLE;                                // 禁止扫描模式 
    hadc.Init.EOCSelection = ADC_EOC_SINGLE_CONV;                    // 关闭EOC中断 
    hadc.Init.LowPowerAutoWait = DISABLE;                            // 自动低功耗关闭 
    hadc.Init.ContinuousConvMode = DISABLE;                          // 关闭连续转换 
    hadc.Init.NbrOfConversion = 1;                                   // 1个转换在规则序列中 
    hadc.Init.DiscontinuousConvMode = DISABLE;                       // 禁止不连续采样模式 
    hadc.Init.NbrOfDiscConversion = 0;                               // 不连续采样通道数为0 
    hadc.Init.ExternalTrigConv = ADC_SOFTWARE_START;                 // 软件触发 
    hadc.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;  // 使用软件触发 
    hadc.Init.Overrun = ADC_OVR_DATA_OVERWRITTEN;                    // 有新的数据的死后直接覆盖掉旧数据 
    hadc.Init.OversamplingMode = DISABLE;                            // 过采样关闭 
    hadc.Init.ConversionDataManagement = ADC_CONVERSIONDATA_DR;      // 规则通道的数据仅仅保存在DR寄存器里面 

    HAL_ADC_Init(&hadc);
		
    // ADC校准 
    HAL_ADCEx_Calibration_Start(&hadc, ADC_CALIB_OFFSET, ADC_SINGLE_ENDED);
}

/******************************************************************************
	    函数说明：获取ADC转换结果
	    入口数据：ch: ADC通道号
	    返回值：  ADC转换结果
	    注  意：  ADC_CHANNEL_14对应PA2
	   					 ADC_CHANNEL_15对应PA3
	   					 ADC_CHANNEL_16对应PA0
	   					 ADC_CHANNEL_17对应PA1
 *****************************************************************************/
uint32_t adc_get_result(uint32_t ch)
{
    ADC_ChannelConfTypeDef sConfig;

    sConfig.Channel = ch;                                   // 通道 
    sConfig.Rank = ADC_REGULAR_RANK_1;                      // 序列 
    sConfig.SamplingTime = ADC_SAMPLETIME_32CYCLES_5;       // 采样时间，32.5个ADC周期 
    sConfig.SingleDiff = ADC_SINGLE_ENDED;                  // 单边采集 
    sConfig.OffsetNumber = ADC_OFFSET_NONE;                 // 不使用偏移量的通道 
    sConfig.Offset = 0;                                     // 偏移量为0 
    HAL_ADC_ConfigChannel(&hadc, &sConfig);                 // 通道配置 

    HAL_ADC_Start(&hadc);                                   // 开启ADC 
    HAL_ADC_PollForConversion(&hadc, 10);                   // 轮询转换 
    return HAL_ADC_GetValue(&hadc);                         // 返回最近一次ADC1规则组的转换结果 
}
/********************************************ADC+DMA+TIM多通道采集****************************************************/
uint8_t ADC_Transfer_Flag=0;

#if defined ( __ICCARM__ )
#pragma location = 0x38000000
uint16_t AD_Value[ADC_SAMPLE_PNUM][ADC_SAMPLE_CNUM];
#elif defined ( __CC_ARM )
ALIGN_32BYTES(__attribute__((section (".RAM_D3"))) uint16_t AD_Value[ADC_SAMPLE_PNUM][ADC_SAMPLE_CNUM]);
#endif

ADC_HandleTypeDef ADC1_Handler;
ADC_ChannelConfTypeDef ADC1_ChanConf;
DMA_HandleTypeDef ADC1DMA_Handler;
TIM_HandleTypeDef TIM3_Handler;      //定时器句柄

void MYDMA_Config(void)
{ 
    __HAL_RCC_DMA1_CLK_ENABLE();//DMA1时钟使能	
    //Tx DMA配置
    ADC1DMA_Handler.Instance=DMA1_Stream0;        
    ADC1DMA_Handler.Init.Request = DMA_REQUEST_ADC1;                 //数据流选择
    ADC1DMA_Handler.Init.Direction=DMA_PERIPH_TO_MEMORY;             //外设到存储器
    ADC1DMA_Handler.Init.PeriphInc=DMA_PINC_DISABLE;                 //外设非增量模式
    ADC1DMA_Handler.Init.MemInc=DMA_MINC_ENABLE;                     //存储器增量模式
    ADC1DMA_Handler.Init.PeriphDataAlignment=DMA_PDATAALIGN_HALFWORD;//外设数据长度:16位
    ADC1DMA_Handler.Init.MemDataAlignment=DMA_MDATAALIGN_HALFWORD;   //存储器数据长度:16位
    ADC1DMA_Handler.Init.Mode=DMA_CIRCULAR;                          //外设循环模式
    ADC1DMA_Handler.Init.Priority=DMA_PRIORITY_MEDIUM;               //中等优先级
    ADC1DMA_Handler.Init.FIFOMode=DMA_FIFOMODE_DISABLE;              //禁止FIFO
    HAL_DMA_DeInit(&ADC1DMA_Handler);   
    HAL_DMA_Init(&ADC1DMA_Handler);
	
	  __HAL_LINKDMA(&ADC1_Handler,DMA_Handle,ADC1DMA_Handler);    //将DMA与ADC1联系起来(发送DMA)
    
	  HAL_NVIC_SetPriority(DMA1_Stream0_IRQn, 3, 3);//开启DMA中断
    HAL_NVIC_EnableIRQ(DMA1_Stream0_IRQn);
}

void Adc_Timer_Init(uint16_t arr,uint16_t psc)                        //定时器3初始化
{
    TIM_ClockConfigTypeDef sClockSourceConfig;
    TIM_MasterConfigTypeDef sMasterConfig;
	  __HAL_RCC_TIM3_CLK_ENABLE();                             //使能TIM3时钟

    TIM3_Handler.Instance=TIM3;                              //通用定时器3
    TIM3_Handler.Init.Prescaler=arr;                         //分频系数
    TIM3_Handler.Init.CounterMode=TIM_COUNTERMODE_UP;        //向上计数器
    TIM3_Handler.Init.Period=psc;                        	   //自动装载值
    TIM3_Handler.Init.ClockDivision=TIM_CLOCKDIVISION_DIV1;  //时钟分频因子
    HAL_TIM_Base_Init(&TIM3_Handler);						             //定时器3初始化
    
    sClockSourceConfig.ClockSource=TIM_CLOCKSOURCE_INTERNAL;
    HAL_TIM_ConfigClockSource(&TIM3_Handler, &sClockSourceConfig);
      
    sMasterConfig.MasterOutputTrigger = TIM_TRGO_UPDATE;
    sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
      
    HAL_TIMEx_MasterConfigSynchronization(&TIM3_Handler, &sMasterConfig);
	  __HAL_TIM_ENABLE(&TIM3_Handler);						//开启定时器3
}

// 设置TIM3采样率 参数：1>预设采样率 返回：实际采样率
float Set_SamplingFre( float fs )
{
		uint32_t psc = 1;
		uint32_t arr = 1;
		HAL_TIM_Base_Stop(&TIM3_Handler);
		do																	// 循环查找满足条件的PSC和ARR值
		{
			arr = 200000000 / (fs * psc);
			psc ++;
		}
		while( arr > 65000 );
		psc --;	
		fs = (float)200000000 / (psc * arr); // 由PSC和ARR算出实际采样率
		TIM3 -> ARR = arr - 1;							// 改变定时器重装载值改变采样率
		TIM3 -> PSC = psc - 1;							// 改变定时器分频系数改变采样率
		return fs;
}

void MY_ADC_Init(void)
{
	  GPIO_InitTypeDef GPIO_Initure;
    __HAL_RCC_ADC12_CLK_ENABLE();           //使能ADC12时钟
    __HAL_RCC_GPIOC_CLK_ENABLE();			      //开启GPIOA时钟
	
    GPIO_Initure.Pin=GPIO_PIN_1 | GPIO_PIN_4 | GPIO_PIN_0|GPIO_PIN_5; //PA1-3
    GPIO_Initure.Mode=GPIO_MODE_ANALOG;     //模拟
    GPIO_Initure.Pull=GPIO_NOPULL;          //不带上下拉
    HAL_GPIO_Init(GPIOC,&GPIO_Initure);	
	
	  ADC1_Handler.Instance=ADC1;
		ADC1_Handler.Init.ClockPrescaler        = ADC_CLOCK_SYNC_PCLK_DIV2;
		ADC1_Handler.Init.Resolution            = ADC_RESOLUTION_16B;        					 /* 16位分辨率 */
		ADC1_Handler.Init.ScanConvMode          = ADC_SCAN_ENABLE;          					 /* 开启扫描，因为仅开三个通道 */
		ADC1_Handler.Init.EOCSelection          = ADC_EOC_SINGLE_CONV;       					 /* EOC转换结束标志 */
		ADC1_Handler.Init.LowPowerAutoWait      = DISABLE;                   					 /* 禁止低功耗自动延迟特性 */
		ADC1_Handler.Init.ContinuousConvMode    = DISABLE;                   					 /* 禁止自动转换，采用的定时器触发转换 */
		ADC1_Handler.Init.NbrOfConversion       = ADC_SAMPLE_CNUM;                         					 /* 使用了2个转换通道 */
		ADC1_Handler.Init.DiscontinuousConvMode = DISABLE;                             /* 禁止不连续模式 */
		ADC1_Handler.Init.NbrOfDiscConversion   = 0;                                   /* 禁止不连续模式后，此参数忽略，此位是用来配置*/    
		ADC1_Handler.Init.ExternalTrigConv      = ADC_EXTERNALTRIG_T3_TRGO;            /* 定时器1的CC1触发 */
		ADC1_Handler.Init.ExternalTrigConvEdge  = ADC_EXTERNALTRIGCONVEDGE_RISING;     /* 上升沿触发 */
		ADC1_Handler.Init.ConversionDataManagement = ADC_CONVERSIONDATA_DMA_CIRCULAR;  /* DMA循环模式接收ADC*/
		ADC1_Handler.Init.LeftBitShift=  ADC_LEFTBITSHIFT_NONE;                        /*转换的数据 */
		ADC1_Handler.Init.Overrun = ADC_OVR_DATA_OVERWRITTEN;											     /* ADC转换溢出的话，覆盖ADC的数据寄存器 */
		ADC1_Handler.Init.OversamplingMode = DISABLE;   											         /* 禁止过采样 */
				
		HAL_ADC_Init(&ADC1_Handler);                                 //初始化
				
			ADC1_ChanConf.Channel      = ADC_CHANNEL_10;                /* 配置使用的ADC通道 *///C0
		ADC1_ChanConf.Rank         = ADC_REGULAR_RANK_1;            /* 采样序列里的第1个 */
		ADC1_ChanConf.SamplingTime = ADC_SAMPLETIME_16CYCLES_5;     /* 采样周期 */
		ADC1_ChanConf.SingleDiff   = ADC_SINGLE_ENDED;              /* 单端输入 */
		ADC1_ChanConf.OffsetNumber = ADC_OFFSET_NONE;               /* 无偏移 */ 
		ADC1_ChanConf.Offset = 0;                                   /* 无偏移的情况下，此参数忽略 */
		HAL_ADC_ConfigChannel(&ADC1_Handler,&ADC1_ChanConf);        //通道配置
		
    ADC1_ChanConf.Channel      = ADC_CHANNEL_11;                /* 配置使用的ADC通道 *///C1
    ADC1_ChanConf.Rank         = ADC_REGULAR_RANK_2;            /* 采样序列里的第2个 */	
    HAL_ADC_ConfigChannel(&ADC1_Handler,&ADC1_ChanConf);        //通道配置
		
		ADC1_ChanConf.Channel      = ADC_CHANNEL_4;                /* 配置使用的ADC通道 *///C4
    ADC1_ChanConf.Rank         = ADC_REGULAR_RANK_3;            /* 采样序列里的第3个 */	
    HAL_ADC_ConfigChannel(&ADC1_Handler,&ADC1_ChanConf);        //通道配置
		
		ADC1_ChanConf.Channel      = ADC_CHANNEL_8;                /* 配置使用的ADC通道 *///C4
    ADC1_ChanConf.Rank         = ADC_REGULAR_RANK_4;            /* 采样序列里的第3个 */	
    HAL_ADC_ConfigChannel(&ADC1_Handler,&ADC1_ChanConf);        //通道配置
		
		HAL_ADCEx_Calibration_Start(&ADC1_Handler, ADC_CALIB_OFFSET, ADC_SINGLE_ENDED);//ADC校准
		
		MYDMA_Config();                    //DMA初始化
		Adc_Timer_Init(10000 - 1, 1 - 1);  //定时器初始化
		Set_SamplingFre(40000);
		HAL_TIM_Base_Start(&TIM3_Handler); //开启定时器3
		HAL_ADC_Start_DMA(&ADC1_Handler,(uint32_t *)AD_Value, sizeof(AD_Value));//开启ADC和DMA
}


void DMA1_Stream0_IRQHandler(void)
{
	  //打印ADC的数据

	  HAL_DMA_GetState(&ADC1DMA_Handler);
	  HAL_DMA_IRQHandler(&ADC1DMA_Handler);
}