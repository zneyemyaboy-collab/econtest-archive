/************************************************
STM32H743 裸机开发
          HAL库版本
作者：ZhouA  VERSION 1.0
************************************************/
#include "spwm.h" 

uint8_t PWM_flag;
uint8_t PWM_flag2;

TIM_HandleTypeDef htim1; // 定义定时器1句柄
TIM_OC_InitTypeDef htim1OC;

TIM_HandleTypeDef htim8; // 定义定时器1句柄
TIM_OC_InitTypeDef htim8OC;

/******************************************************************************
			函数说明：配置高级定时器1作为PWM输出，并开启死区互补功能
			入口数据：arr 自动重载寄存器值
								psc 预分频器
								deadtime 死区时间，单位为定时器的时钟周期
			返回值：  无
			注  意：高级定时器的时钟为APB2时钟的2倍, 而APB2为100M, 所以定时器时钟 = 200Mhz
******************************************************************************/
void TIM1_SPWM_Init(uint32_t arr, uint32_t psc)
{
    // 使能定时器1和GPIO时钟
    __HAL_RCC_TIM1_CLK_ENABLE();
	  __HAL_RCC_GPIOE_CLK_ENABLE(); // 使能 GPIOE 时钟

    GPIO_InitTypeDef GPIO_InitStruct;
	
    // GPIO口配置
	  GPIO_InitStruct.Pin = GPIO_PIN_8 | GPIO_PIN_9 | GPIO_PIN_10 | GPIO_PIN_11 | GPIO_PIN_12 | GPIO_PIN_13;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;                             // 复用推挽输出
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;                               // 下拉
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;                       // 高速
    GPIO_InitStruct.Alternate = GPIO_AF1_TIM1;                          // 选择 TIM1 的复用功能
    HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);                             // 初始化 GPIOE
	
    // 初始化定时器
    htim1.Instance = TIM1;                                                    // 定时器8 
    htim1.Init.Prescaler = psc;                                               // 定时器分频 
    htim1.Init.CounterMode = TIM_COUNTERMODE_UP;                              // 递增计数模式 
    htim1.Init.Period = arr;                                                  // 自动重装载值 
    htim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV4;                        // CKD[1:0] = 10, tDTS = 4 * tCK_INT = Ft / 4 = 50Mhz
    htim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;             // 使能影子寄存器TIMx_ARR 
    HAL_TIM_PWM_Init(&htim1);                                                 // 初始化PWM 
		
    // PWM通道配置
		htim1OC.OCMode = TIM_OCMODE_PWM2;                                       // PWM模式2 
    htim1OC.OCPolarity = TIM_OCPOLARITY_HIGH;                               // OCy 高电平有效 
    htim1OC.OCNPolarity = TIM_OCPOLARITY_HIGH;                              // OCyN 高电平有效 
    htim1OC.OCIdleState = TIM_OCIDLESTATE_SET;                            // 当MOE=0，OCx=1 
    htim1OC.OCNIdleState = TIM_OCNIDLESTATE_SET;                          // 当MOE=0，OCxN=1 

    HAL_TIM_PWM_ConfigChannel(&htim1, &htim1OC, TIM_CHANNEL_1); // 配置PWM通道1
    HAL_TIM_PWM_ConfigChannel(&htim1, &htim1OC, TIM_CHANNEL_2); // 配置PWM通道2
		
    // 关闭定时器
    CtrlPWM1Outputs(0);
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
    // 使能定时器8和GPIO时钟
    __HAL_RCC_TIM8_CLK_ENABLE();
	  __HAL_RCC_GPIOA_CLK_ENABLE(); // 使能 GPIOA 时钟
		__HAL_RCC_GPIOB_CLK_ENABLE(); // 使能 GPIOB 时钟
	  __HAL_RCC_GPIOC_CLK_ENABLE(); // 使能 GPIOC 时钟
	
    GPIO_InitTypeDef GPIO_InitStruct;
	
    // GPIO口配置，配置引脚作为 TIM8 的 PWM 输出 
    // PWM1:PC6、PA7 
    // PWM2:PC7、PB0 
    GPIO_InitStruct.Pin = GPIO_PIN_7;                       
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;                             // 复用推挽输出
    GPIO_InitStruct.Pull = GPIO_PULLDOWN;                               // 下拉
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;                       // 高速
    GPIO_InitStruct.Alternate = GPIO_AF3_TIM8;                          // 选择 TIM8 的复用功能
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);                             // 初始化 GPIOA
    GPIO_InitStruct.Pin = GPIO_PIN_0;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);                             // 初始化 GPIOB
    GPIO_InitStruct.Pin = GPIO_PIN_6 | GPIO_PIN_7 ;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct); 
	
    // 初始化定时器
    htim8.Instance = TIM8;                                                    // 定时器8 
    htim8.Init.Prescaler = psc;                                               // 定时器分频 
    htim8.Init.CounterMode = TIM_COUNTERMODE_UP;                              // 递增计数模式 
    htim8.Init.Period = arr;                                                  // 自动重装载值 
    htim8.Init.ClockDivision = TIM_CLOCKDIVISION_DIV4;                        // CKD[1:0] = 10, tDTS = 4 * tCK_INT = Ft / 4 = 50Mhz
    htim8.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;             // 使能影子寄存器TIMx_ARR 
    HAL_TIM_PWM_Init(&htim8);                                                 // 初始化PWM 
		
    // PWM通道配置
		htim8OC.OCMode = TIM_OCMODE_PWM1;                                       // PWM模式1 
    htim8OC.OCPolarity = TIM_OCPOLARITY_LOW;                                // OCy 低电平有效 
    htim8OC.OCNPolarity = TIM_OCNPOLARITY_LOW;                              // OCyN 低电平有效 
    htim8OC.OCIdleState = TIM_OCIDLESTATE_SET;                              // 当MOE=0，OCx=1 
    htim8OC.OCNIdleState = TIM_OCNIDLESTATE_SET;                            // 当MOE=0，OCxN=1 

    HAL_TIM_PWM_ConfigChannel(&htim8, &htim8OC, TIM_CHANNEL_1); // 配置PWM通道1
    HAL_TIM_PWM_ConfigChannel(&htim8, &htim8OC, TIM_CHANNEL_2); // 配置PWM通道2
		
    // 关闭定时器
    CtrlPWM8Outputs(0);
}

/******************************************************************************
			函数说明：控制PWM1的输出
			入口数据：mode: 1-开启所有PWM输出，0-关闭所有PWM输出
			返回值：  无
******************************************************************************/
void CtrlPWM1Outputs(uint8_t mode)
{
	 if(mode==1)
	 {
		  // 开启PWM通道
		  __HAL_TIM_MOE_ENABLE(&htim1);
		  HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
		  HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_2);
			HAL_TIMEx_PWMN_Start(&htim1, TIM_CHANNEL_1);
			HAL_TIMEx_PWMN_Start(&htim1, TIM_CHANNEL_2);  
		  PWM_flag=1;
	 }
	 else
	 {
		  // 关闭所有PWM输出
		  PWM_flag=0;
		  __HAL_TIM_MOE_DISABLE(&htim1);
		  HAL_TIM_PWM_Stop(&htim1, TIM_CHANNEL_1);
		  HAL_TIM_PWM_Stop(&htim1, TIM_CHANNEL_2);
			HAL_TIMEx_PWMN_Stop(&htim1, TIM_CHANNEL_1);
			HAL_TIMEx_PWMN_Stop(&htim1, TIM_CHANNEL_2);
	 }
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
		  // 开启PWM通道
		  __HAL_TIM_MOE_ENABLE(&htim8);
		  HAL_TIM_PWM_Start(&htim8, TIM_CHANNEL_1);
		  HAL_TIM_PWM_Start(&htim8, TIM_CHANNEL_2);
			HAL_TIMEx_PWMN_Start(&htim8, TIM_CHANNEL_1);
			HAL_TIMEx_PWMN_Start(&htim8, TIM_CHANNEL_2);  
		  PWM_flag2=1;
	 }
	 else
	 {
		  // 关闭所有PWM输出
		  PWM_flag2=0;
		  __HAL_TIM_MOE_DISABLE(&htim8);
		  HAL_TIM_PWM_Stop(&htim8, TIM_CHANNEL_1);
		  HAL_TIM_PWM_Stop(&htim8, TIM_CHANNEL_2);
			HAL_TIMEx_PWMN_Stop(&htim8, TIM_CHANNEL_1);
			HAL_TIMEx_PWMN_Stop(&htim8, TIM_CHANNEL_2);
	 }
}

TIM_HandleTypeDef tim2_handle;                    // 定义定时器句柄

// Timer2 中断配置函数
void INT_TIM2_Config(void) 
{
    TIM_ClockConfigTypeDef sClockSourceConfig;        // 定义时钟源配置结构体
    TIM_MasterConfigTypeDef sMasterConfig;            // 定义主从模式配置结构体

    __HAL_RCC_TIM2_CLK_ENABLE();                      // 使能 TIM2 时钟

    tim2_handle.Instance = TIM2;                                         // 设置定时器实例为 TIM2
    tim2_handle.Init.Prescaler = 0;                                      // 设置预分频器值
    tim2_handle.Init.CounterMode = TIM_COUNTERMODE_UP;                   // 设置计数模式为向上计数
    tim2_handle.Init.Period = 10000;                                       // 设置自动重装载值
    tim2_handle.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;             // 设置时钟分频
    tim2_handle.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE; // 禁用自动重装载预装载
    HAL_TIM_Base_Init(&tim2_handle);                                     // 初始化定时器

    sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;           // 设置时钟源为内部时钟
    HAL_TIM_ConfigClockSource(&tim2_handle, &sClockSourceConfig);        // 配置时钟源

    sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;                  // 设置主输出触发为复位
    sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;         // 禁用主从模式
    HAL_TIMEx_MasterConfigSynchronization(&tim2_handle, &sMasterConfig); // 配置主从模式同步

    HAL_NVIC_SetPriority(TIM2_IRQn, 1, 1);            // 设置中断优先级
    HAL_NVIC_EnableIRQ(TIM2_IRQn);                    // 使能 TIM2 中断

    HAL_TIM_Base_Stop_IT(&tim2_handle);              // 启动定时器中断
}

void Timer2_Start(void)
{
	  HAL_TIM_Base_Start_IT(&tim2_handle);              // 启动定时器中断
}

//中断处理函数
void TIM2_IRQHandler(void)
{
    HAL_TIM_IRQHandler(&tim2_handle);
}