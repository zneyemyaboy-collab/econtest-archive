/************************************************
STM32H743 裸机开发
          HAL库版本
作者：ZhouA  VERSION 1.0
************************************************/
#include "spwm.h" 

TIM_HandleTypeDef htim8; // 定义定时器8句柄
TIM_BreakDeadTimeConfigTypeDef sBreakDeadTimeConfig; //定义死区互补句柄

uint16_t sin_tab[SIN_TAB_SIZE ];

/******************************************************************************
 * 函数说明：生成正弦波数据
 * 入口数据：point - 正弦波数据点数
 *          maxnum - 正弦波的最大值
 * 返回值：无
******************************************************************************/
void get_sin_tab(uint16_t point, uint16_t maxnum)
{
    for (uint16_t i = 0; i < point; i++)
    {
        sin_tab[i] = (uint16_t)((sin((2 * PI * i) / point) + 1) * (maxnum / 2));
    }
}

/******************************************************************************
			函数说明：配置高级定时器8作为PWM输出，并开启死区互补功能
			入口数据：arr 自动重载寄存器值
								psc 预分频器
								deadtime 死区时间，单位为定时器的时钟周期
			返回值：  无
			注  意：高级定时器的时钟为APB2时钟的2倍, 而APB2为100M, 所以定时器时钟 = 200Mhz
******************************************************************************/
void TIM8_SPWM_Init(uint32_t arr, uint32_t psc)
{
	  GPIO_InitTypeDef GPIO_InitStruct;
	  TIM_OC_InitTypeDef sConfigOC;
	
    // 使能定时器8和GPIO时钟
    __HAL_RCC_TIM8_CLK_ENABLE();
	  __HAL_RCC_GPIOA_CLK_ENABLE(); // 使能 GPIOA 时钟
	  __HAL_RCC_GPIOB_CLK_ENABLE(); // 使能 GPIOB 时钟
    __HAL_RCC_GPIOC_CLK_ENABLE(); // 使能 GPIOC 时钟

    // GPIO口配置，配置引脚 PC6、PA7、PC7 和 PB0 作为 TIM8 的 PWM 输出
    GPIO_InitStruct.Pin = GPIO_PIN_7|GPIO_PIN_6;                        // PA6为刹车引脚 
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;                             // 复用推挽输出
    GPIO_InitStruct.Pull = GPIO_PULLUP;                                 // 上拉
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;                       // 高速
    GPIO_InitStruct.Alternate = GPIO_AF3_TIM8;                          // 选择 TIM8 的复用功能
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);                             // 初始化 GPIOA
    GPIO_InitStruct.Pin = GPIO_PIN_0;
	  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);                             // 初始化 GPIOB
	   GPIO_InitStruct.Pin = GPIO_PIN_6 | GPIO_PIN_7;
	  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);                             // 初始化 GPIOC
	
    // 初始化定时器
    htim8.Instance = TIM8;                                                    // 定时器8 
    htim8.Init.Prescaler = psc;                                               // 定时器分频 
    htim8.Init.CounterMode = TIM_COUNTERMODE_UP;                              // 递增计数模式 
    htim8.Init.Period = arr;                                                  // 自动重装载值 
    htim8.Init.ClockDivision = TIM_CLOCKDIVISION_DIV4;                        // CKD[1:0] = 10, tDTS = 4 * tCK_INT = Ft / 4 = 50Mhz
    htim8.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;             // 使能影子寄存器TIMx_ARR 
    HAL_TIM_PWM_Init(&htim8);                                                 // 初始化PWM 
		
    // PWM通道配置
		sConfigOC.OCMode = TIM_OCMODE_PWM1;                                       // PWM模式1 
    sConfigOC.OCPolarity = TIM_OCPOLARITY_LOW;                                // OCy 低电平有效 
    sConfigOC.OCNPolarity = TIM_OCNPOLARITY_LOW;                              // OCyN 低电平有效 
    sConfigOC.OCIdleState = TIM_OCIDLESTATE_SET;                              // 当MOE=0，OCx=1 
    sConfigOC.OCNIdleState = TIM_OCNIDLESTATE_SET;                            // 当MOE=0，OCxN=1 

    HAL_TIM_PWM_ConfigChannel(&htim8, &sConfigOC, TIM_CHANNEL_1); // 配置PWM通道1，对应PC6、PA7
    HAL_TIM_PWM_ConfigChannel(&htim8, &sConfigOC, TIM_CHANNEL_2); // 配置PWM通道2，对应PC7、PB0
		
    // 设置死区参数，开启死区中断
    sBreakDeadTimeConfig.OffStateRunMode = TIM_OSSR_DISABLE;                   // 运行模式的关闭输出状态 
    sBreakDeadTimeConfig.OffStateIDLEMode = TIM_OSSI_DISABLE;                  // 空闲模式的关闭输出状态 
    sBreakDeadTimeConfig.LockLevel = TIM_LOCKLEVEL_OFF;                        // 不用寄存器锁功能 
    sBreakDeadTimeConfig.BreakState = TIM_BREAK_ENABLE;                        // 使能刹车输入 
    sBreakDeadTimeConfig.BreakPolarity = TIM_BREAKPOLARITY_LOW;                // 刹车输入有效信号极性为低 
    sBreakDeadTimeConfig.BreakFilter = 0;                                      // 刹车输入信号滤波设置 
    sBreakDeadTimeConfig.Break2State = TIM_BREAK2_DISABLE;                     // 不使用断路2 
    sBreakDeadTimeConfig.AutomaticOutput = TIM_AUTOMATICOUTPUT_ENABLE;         // 使能AOE位，允许刹车结束后自动恢复输出 
    HAL_TIMEx_ConfigBreakDeadTime(&htim8, &sBreakDeadTimeConfig);

    // 启用定时器中断
    HAL_NVIC_SetPriority(TIM8_UP_TIM13_IRQn, 1, 3); // 设置中断优先级
    HAL_NVIC_EnableIRQ(TIM8_UP_TIM13_IRQn);         // 使能中断

    // 启用定时器更新中断
    __HAL_TIM_ENABLE_IT(&htim8, TIM_IT_UPDATE);
		
    // 关闭定时器
    CtrlPWM8Outputs(0);
}

/******************************************************************************
			函数说明： 定时器TIMX 设置输出比较值 & 死区时间
			入口数据： ccr: 输出比较值
								dtg: 死区时间 
			返回值：   无
			注  意：   dtg[7:5]=0xx时, 死区时间 = dtg[7:0] * tDTS
		  					 dtg[7:5]=10x时, 死区时间 = (64 + dtg[5:0]) * 2  * tDTS
		  					 dtg[7:5]=110时, 死区时间 = (32 + dtg[4:0]) * 8  * tDTS
		  					 dtg[7:5]=111时, 死区时间 = (32 + dtg[4:0]) * 16 * tDTS
		  					 tDTS = 1 / (Ft /  CKD[1:0]) = 1 / 50M = 20ns
******************************************************************************/
void DeadTime_Set(uint16_t ccr, uint8_t dtg)
{
    sBreakDeadTimeConfig.DeadTime = dtg;
    HAL_TIMEx_ConfigBreakDeadTime(&htim8, &sBreakDeadTimeConfig);        // 重设死区时间 
    __HAL_TIM_MOE_ENABLE(&htim8);                                        // MOE=1,使能主输出     
    TIM8->CCR1 = ccr; // 设置通道1的占空比
	  TIM8->CCR2 = ccr; // 设置通道2的占空比
}

/******************************************************************************
			函数说明：控制PWM8的输出
			入口数据：mode: 1-开启所有PWM输出，0-关闭所有PWM输出
			返回值：  无
******************************************************************************/
void CtrlPWM8Outputs(uint8_t mode)
{
	 if(mode==1)
	 {
		  // 开启所有PWM输出
		  HAL_TIM_PWM_Start(&htim8, TIM_CHANNEL_1);
		  HAL_TIM_PWM_Start(&htim8, TIM_CHANNEL_2);
			HAL_TIMEx_PWMN_Start(&htim8, TIM_CHANNEL_1);
			HAL_TIMEx_PWMN_Start(&htim8, TIM_CHANNEL_2);
	 }
	 else
	 {
		  // 关闭所有PWM输出
		  HAL_TIM_PWM_Stop(&htim8, TIM_CHANNEL_1);
		  HAL_TIM_PWM_Stop(&htim8, TIM_CHANNEL_2);
			HAL_TIMEx_PWMN_Stop(&htim8, TIM_CHANNEL_1);
			HAL_TIMEx_PWMN_Stop(&htim8, TIM_CHANNEL_2);
	 }
}

/******************************************************************************
			函数说明：设置定时器1通道1的占空比
			入口数据：Compare：通道的占空比值
			返回值：  无
******************************************************************************/
void PWM_SetCompare(uint16_t Compare)
{
    TIM8->CCR1 = Compare; // 设置通道1的占空比
	  TIM8->CCR2 = Compare; // 设置通道2的占空比
}

////中断处理函数
//void TIM8_UP_TIM13_IRQHandler(void)
//{
//    HAL_TIM_IRQHandler(&htim8);
//}