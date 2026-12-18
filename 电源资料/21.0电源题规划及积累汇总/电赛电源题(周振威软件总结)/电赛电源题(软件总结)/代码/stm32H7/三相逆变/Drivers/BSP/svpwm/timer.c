/************************************************
STM32H743 裸机开发
          HAL库版本
作者：ZhouA  VERSION 1.0
************************************************/
#include "timer.h"
#include "IRQ_task.h"

uint32_t ARR = 12500-1;

TIM_HandleTypeDef svpwm_timer;                 // 定义定时器8句柄
TIM_BreakDeadTimeConfigTypeDef svpwm_DeadTime; // 定义死区互补句柄
TIM_OC_InitTypeDef svpwm_OC;
GPIO_InitTypeDef svpwm_GPIO;
		
// SVPWM初始化
void SVPWM_Init() 
{
    __HAL_RCC_TIM8_CLK_ENABLE();  // 使能定时器时钟
    __HAL_RCC_GPIOA_CLK_ENABLE(); // 使能 GPIOA 时钟
    __HAL_RCC_GPIOB_CLK_ENABLE(); // 使能 GPIOB 时钟
    __HAL_RCC_GPIOC_CLK_ENABLE(); // 使能 GPIOC 时钟

    // GPIO口配置，配置引脚作为 TIM8 的 PWM 输出 
    // PWM1:PC6、PA7 
    // PWM2:PC7、PB0 
    // PWM3:PC8、PB1
    svpwm_GPIO.Pin = GPIO_PIN_7;                       
    svpwm_GPIO.Mode = GPIO_MODE_AF_PP;                             // 复用推挽输出
    svpwm_GPIO.Pull = GPIO_PULLUP;                                 // 上拉
    svpwm_GPIO.Speed = GPIO_SPEED_FREQ_HIGH;                       // 高速
    svpwm_GPIO.Alternate = GPIO_AF3_TIM8;                          // 选择 TIM8 的复用功能
    HAL_GPIO_Init(GPIOA, &svpwm_GPIO);                             // 初始化 GPIOA

    svpwm_GPIO.Pin = GPIO_PIN_0 | GPIO_PIN_1;
    HAL_GPIO_Init(GPIOB, &svpwm_GPIO);                             // 初始化 GPIOB

    svpwm_GPIO.Pin = GPIO_PIN_6 | GPIO_PIN_7 | GPIO_PIN_8;
    HAL_GPIO_Init(GPIOC, &svpwm_GPIO);                             // 初始化 GPIOC

    // 刹车引脚 PA6                      
    svpwm_GPIO.Pin = GPIO_PIN_6;
    HAL_GPIO_Init(GPIOA, &svpwm_GPIO);                             // 初始化 GPIOA

    // 初始化定时器
    svpwm_timer.Instance = TIM8;                                                    // 定时器8 
    svpwm_timer.Init.Prescaler = 0;                                               // 定时器分频 
    svpwm_timer.Init.CounterMode = TIM_COUNTERMODE_UP;                              // 递增计数模式 
    svpwm_timer.Init.Period = ARR;                                                  // 自动重装载值 
    svpwm_timer.Init.ClockDivision = TIM_CLOCKDIVISION_DIV4;                        // CKD[1:0] = 10, tDTS = 4 * tCK_INT = Ft / 4 = 50Mhz
    svpwm_timer.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;             // 使能影子寄存器TIMx_ARR 
    HAL_TIM_PWM_Init(&svpwm_timer);                                                 // 初始化PWM 

    // PWM通道配置
    svpwm_OC.OCMode = TIM_OCMODE_PWM1;                                       // PWM模式1 
    svpwm_OC.OCPolarity = TIM_OCPOLARITY_LOW;                                // OCy 低电平有效 
    svpwm_OC.OCNPolarity = TIM_OCNPOLARITY_LOW;                              // OCyN 低电平有效 
    svpwm_OC.OCIdleState = TIM_OCIDLESTATE_SET;                              // 当MOE=0，OCx=1 
    svpwm_OC.OCNIdleState = TIM_OCNIDLESTATE_SET;                            // 当MOE=0，OCxN=1 

    HAL_TIM_PWM_ConfigChannel(&svpwm_timer, &svpwm_OC, TIM_CHANNEL_1); // 配置PWM通道1，对应PC6、PA7
    HAL_TIM_PWM_ConfigChannel(&svpwm_timer, &svpwm_OC, TIM_CHANNEL_2); // 配置PWM通道2，对应PC7、PB0
    HAL_TIM_PWM_ConfigChannel(&svpwm_timer, &svpwm_OC, TIM_CHANNEL_3); // 配置PWM通道3，对应PC8、PB1

    // 设置死区参数，开启死区中断
//    svpwm_DeadTime.OffStateRunMode = TIM_OSSR_DISABLE;                   // 运行模式的关闭输出状态 
//    svpwm_DeadTime.OffStateIDLEMode = TIM_OSSI_DISABLE;                  // 空闲模式的关闭输出状态 
//    svpwm_DeadTime.LockLevel = TIM_LOCKLEVEL_OFF;                        // 不用寄存器锁功能 
//    svpwm_DeadTime.BreakState = TIM_BREAK_ENABLE;                        // 使能刹车输入 
//    svpwm_DeadTime.BreakPolarity = TIM_BREAKPOLARITY_LOW;                // 刹车输入有效信号极性为低 
//    svpwm_DeadTime.BreakFilter = 0;                                      // 刹车输入信号滤波设置 
//    svpwm_DeadTime.Break2State = TIM_BREAK2_DISABLE;                     // 不使用断路2 
//    svpwm_DeadTime.AutomaticOutput = TIM_AUTOMATICOUTPUT_ENABLE;         // 使能AOE位，允许刹车结束后自动恢复输出 
//    HAL_TIMEx_ConfigBreakDeadTime(&svpwm_timer, &svpwm_DeadTime);

    // 启动PWM通道
    HAL_TIM_PWM_Start(&svpwm_timer, TIM_CHANNEL_1);
    HAL_TIM_PWM_Start(&svpwm_timer, TIM_CHANNEL_2);
    HAL_TIM_PWM_Start(&svpwm_timer, TIM_CHANNEL_3);
		HAL_TIMEx_PWMN_Start(&svpwm_timer, TIM_CHANNEL_1);
		HAL_TIMEx_PWMN_Start(&svpwm_timer, TIM_CHANNEL_2);
		HAL_TIMEx_PWMN_Start(&svpwm_timer, TIM_CHANNEL_3);
		
    //SVPWM_DeadTime_Set((ARR/2)+1, 6); // 占空比（主：50%，互补通道：50%）, 死区时间 30ns 
}

void svpwm_off()
{
	 // 关闭PWM通道
	 PWM_flag=0;
	 HAL_TIM_PWM_Stop(&svpwm_timer, TIM_CHANNEL_1);
	 HAL_TIM_PWM_Stop(&svpwm_timer, TIM_CHANNEL_2);
	 HAL_TIM_PWM_Stop(&svpwm_timer, TIM_CHANNEL_3);
	 HAL_TIMEx_PWMN_Stop(&svpwm_timer, TIM_CHANNEL_1);
	 HAL_TIMEx_PWMN_Stop(&svpwm_timer, TIM_CHANNEL_2);
	 HAL_TIMEx_PWMN_Stop(&svpwm_timer, TIM_CHANNEL_3);
	 // 配置 GPIOA 引脚为普通 GPIO
	 svpwm_GPIO.Pin = GPIO_PIN_7;
	 svpwm_GPIO.Mode = GPIO_MODE_OUTPUT_PP;                           // 普通推挽输出
	 svpwm_GPIO.Pull = GPIO_NOPULL;                                   // 无上拉或下拉
	 svpwm_GPIO.Speed = GPIO_SPEED_FREQ_LOW;                          // 低速
	 HAL_GPIO_Init(GPIOA, &svpwm_GPIO);                               // 初始化 GPIOA
   
	 // 配置 GPIOB 引脚为普通 GPIO
	 svpwm_GPIO.Pin = GPIO_PIN_0 | GPIO_PIN_1;
	 svpwm_GPIO.Mode = GPIO_MODE_OUTPUT_PP;                           // 普通推挽输出
	 svpwm_GPIO.Pull = GPIO_NOPULL;                                   // 无上拉或下拉
	 svpwm_GPIO.Speed = GPIO_SPEED_FREQ_LOW;                          // 低速
	 HAL_GPIO_Init(GPIOB, &svpwm_GPIO);                               // 初始化 GPIOB
   
	 // 配置 GPIOC 引脚为普通 GPIO
	 svpwm_GPIO.Pin = GPIO_PIN_6 | GPIO_PIN_7 | GPIO_PIN_8;
	 svpwm_GPIO.Mode = GPIO_MODE_OUTPUT_PP;                           // 普通推挽输出
	 svpwm_GPIO.Pull = GPIO_NOPULL;                                   // 无上拉或下拉
	 svpwm_GPIO.Speed = GPIO_SPEED_FREQ_LOW;                          // 低速
	 HAL_GPIO_Init(GPIOC, &svpwm_GPIO);                               // 初始化 GPIOC

	 HAL_GPIO_WritePin(GPIOA,GPIO_PIN_7,GPIO_PIN_RESET);
   HAL_GPIO_WritePin(GPIOB,GPIO_PIN_0,GPIO_PIN_RESET);
   HAL_GPIO_WritePin(GPIOB,GPIO_PIN_1,GPIO_PIN_RESET);
   HAL_GPIO_WritePin(GPIOC,GPIO_PIN_6,GPIO_PIN_RESET);
   HAL_GPIO_WritePin(GPIOC,GPIO_PIN_7,GPIO_PIN_RESET);
   HAL_GPIO_WritePin(GPIOC,GPIO_PIN_8,GPIO_PIN_RESET);	
}

void svpwm_on()
{
	 svpwm_GPIO.Pin = GPIO_PIN_7;                       
   svpwm_GPIO.Mode = GPIO_MODE_AF_PP;                             // 复用推挽输出
   svpwm_GPIO.Pull = GPIO_PULLUP;                                 // 上拉
   svpwm_GPIO.Speed = GPIO_SPEED_FREQ_HIGH;                       // 高速
   svpwm_GPIO.Alternate = GPIO_AF3_TIM8;                          // 选择 TIM8 的复用功能
   HAL_GPIO_Init(GPIOA, &svpwm_GPIO);                             // 初始化 GPIOA

   svpwm_GPIO.Pin = GPIO_PIN_0 | GPIO_PIN_1;
   HAL_GPIO_Init(GPIOB, &svpwm_GPIO);                             // 初始化 GPIOB

   svpwm_GPIO.Pin = GPIO_PIN_6 | GPIO_PIN_7 | GPIO_PIN_8;
   HAL_GPIO_Init(GPIOC, &svpwm_GPIO);                             // 初始化 GPIOC
	
	 // 启动PWM通道
	 HAL_TIM_PWM_Start(&svpwm_timer, TIM_CHANNEL_1);
	 HAL_TIM_PWM_Start(&svpwm_timer, TIM_CHANNEL_2);
	 HAL_TIM_PWM_Start(&svpwm_timer, TIM_CHANNEL_3);
	 HAL_TIMEx_PWMN_Start(&svpwm_timer, TIM_CHANNEL_1);
	 HAL_TIMEx_PWMN_Start(&svpwm_timer, TIM_CHANNEL_2);
	 HAL_TIMEx_PWMN_Start(&svpwm_timer, TIM_CHANNEL_3);
	 PWM_flag=1;
}

// 设置死区时间
void SVPWM_DeadTime_Set(uint16_t ccr, uint8_t dtg)
{
    svpwm_DeadTime.DeadTime = dtg;
    HAL_TIMEx_ConfigBreakDeadTime(&svpwm_timer, &svpwm_DeadTime);        // 重设死区时间 
    __HAL_TIM_MOE_ENABLE(&svpwm_timer);                                        // MOE=1,使能主输出     
    TIM8->CCR1 = ccr; // 设置通道1的占空比
	  TIM8->CCR2 = ccr; // 设置通道2的占空比
	  TIM8->CCR3 = ccr; // 设置通道2的占空比
}
uint16_t TIM_GetCounter()
{
	 uint16_t Counter;
   __HAL_TIM_GET_COUNTER(&svpwm_timer);
	 return Counter;
}
/***********************************************定时器2配置***************************************************/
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
    tim2_handle.Init.Period = ARR;                                       // 设置自动重装载值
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

    HAL_TIM_Base_Start_IT(&tim2_handle);              // 启动定时器中断
}

//中断处理函数
void TIM2_IRQHandler(void)
{
    HAL_TIM_IRQHandler(&tim2_handle);
}

// Encoder 配置函数
void configureEncoder(void) 
{
    TIM_HandleTypeDef htim1;                          // 定义定时器句柄
    TIM_Encoder_InitTypeDef sConfig;                  // 定义编码器配置结构体
    GPIO_InitTypeDef GPIO_InitStruct;                 // 定义 GPIO 配置结构体

    __HAL_RCC_TIM1_CLK_ENABLE();                      // 使能 TIM1 时钟
    __HAL_RCC_GPIOA_CLK_ENABLE();                     // 使能 GPIOA 时钟
    __HAL_RCC_GPIOB_CLK_ENABLE();                     // 使能 GPIOB 时钟
    __HAL_RCC_SYSCFG_CLK_ENABLE();                    // 使能 SYSCFG 时钟

    // GPIOA 配置
    GPIO_InitStruct.Pin = GPIO_PIN_8 | GPIO_PIN_9;    // 设置引脚为 PA8 和 PA9
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;           // 设置模式为复用推挽输出
    GPIO_InitStruct.Pull = GPIO_NOPULL;               // 无上拉下拉
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;// 设置速度为非常高
    GPIO_InitStruct.Alternate = GPIO_AF1_TIM1;        // 设置复用功能为 TIM1
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);           // 初始化 GPIOA

    htim1.Instance = TIM1;                            // 设置定时器实例为 TIM1
    htim1.Init.Prescaler = 0;                         // 设置预分频器值
    htim1.Init.CounterMode = TIM_COUNTERMODE_UP;      // 设置计数模式为向上计数
    htim1.Init.Period = 4095;                         // 设置自动重装载值
    htim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1; // 设置时钟分频
    htim1.Init.RepetitionCounter = 0;                 // 设置重复计数器值
    HAL_TIM_Encoder_Init(&htim1, &sConfig);           // 初始化编码器

    sConfig.EncoderMode = TIM_ENCODERMODE_TI12;       // 设置编码器模式为 TI12
    sConfig.IC1Polarity = TIM_ICPOLARITY_RISING;      // 设置输入捕获1极性为上升沿
    sConfig.IC1Selection = TIM_ICSELECTION_DIRECTTI;  // 设置输入捕获1选择为直接输入
    sConfig.IC1Prescaler = TIM_ICPSC_DIV1;            // 设置输入捕获1预分频器
    sConfig.IC1Filter = 3;                            // 设置输入捕获1滤波器
    sConfig.IC2Polarity = TIM_ICPOLARITY_RISING;      // 设置输入捕获2极性为上升沿
    sConfig.IC2Selection = TIM_ICSELECTION_DIRECTTI;  // 设置输入捕获2选择为直接输入
    sConfig.IC2Prescaler = TIM_ICPSC_DIV1;            // 设置输入捕获2预分频器
    sConfig.IC2Filter = 3;                            // 设置输入捕获2滤波器
    HAL_TIM_Encoder_Init(&htim1, &sConfig);           // 初始化编码器

    HAL_TIM_Encoder_Start(&htim1, TIM_CHANNEL_1);     // 启动编码器通道1
    HAL_TIM_Encoder_Start(&htim1, TIM_CHANNEL_2);     // 启动编码器通道2

    // 配置 EXTI 中断
    GPIO_InitStruct.Pin = GPIO_PIN_8;                 // 设置引脚为 PA8
    GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;       // 设置模式为上升沿触发中断
    GPIO_InitStruct.Pull = GPIO_PULLUP;               // 上拉
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);           // 初始化 GPIOA

    HAL_NVIC_SetPriority(EXTI9_5_IRQn, 2, 1);         // 设置中断优先级
    HAL_NVIC_EnableIRQ(EXTI9_5_IRQn);                 // 使能 EXTI 中断
}

/***********************************************定时器4配置***************************************************/
TIM_HandleTypeDef tim4_handle;                    // 定义定时器句柄

// Timer4 配置函数
void TIM4_Init(void) 
{
    TIM_ClockConfigTypeDef sClockSourceConfig;        // 定义时钟源配置结构体
    TIM_MasterConfigTypeDef sMasterConfig;            // 定义主从模式配置结构体
    GPIO_InitTypeDef GPIO_InitStruct;
	  TIM_OC_InitTypeDef sConfigOC;
	
    __HAL_RCC_TIM4_CLK_ENABLE();                      // 使能 TIM4 时钟

    __HAL_RCC_GPIOB_CLK_ENABLE(); // 使能 GPIOB 时钟

    // GPIO口配置，配置引脚作为 TIM4 的 PWM 输出 
    GPIO_InitStruct.Pin = GPIO_PIN_7;                       
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;                             // 复用推挽输出
    GPIO_InitStruct.Pull = GPIO_PULLUP;                                 // 上拉
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;                       // 高速
    GPIO_InitStruct.Alternate = GPIO_AF2_TIM4;                          // 选择 TIM4 的复用功能
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);                             // 初始化 GPIOB
	
    tim4_handle.Instance = TIM4;                                         // 设置定时器实例为 TIM4
    tim4_handle.Init.Prescaler = 1-1;                                  // 设置预分频器值
    tim4_handle.Init.CounterMode = TIM_COUNTERMODE_UP;                   // 设置计数模式为向上计数
    tim4_handle.Init.Period = 20000-1;                                   // 设置自动重装载值
    tim4_handle.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;             // 设置时钟分频
    tim4_handle.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE; // 禁用自动重装载预装载
    HAL_TIM_Base_Init(&tim4_handle);                                     // 初始化定时器

    sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;           // 设置时钟源为内部时钟
    HAL_TIM_ConfigClockSource(&tim4_handle, &sClockSourceConfig);        // 配置时钟源

    sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;                  // 设置主输出触发为复位
    sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;         // 禁用主从模式
    HAL_TIMEx_MasterConfigSynchronization(&tim4_handle, &sMasterConfig); // 配置主从模式同步

    // 配置 TIM4 通道为 PWM 模式
		sConfigOC.OCMode = TIM_OCMODE_PWM1;
		sConfigOC.Pulse = 10000;  // 设置 PWM 的占空比，根据需要调整
		sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
		sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
		HAL_TIM_PWM_ConfigChannel(&tim4_handle, &sConfigOC, TIM_CHANNEL_2);  // 选择 TIM4 的通道，这里以 TIM_CHANNEL_2 为例

		// 启动 PWM 输出
		HAL_TIM_PWM_Start(&tim4_handle, TIM_CHANNEL_2);  // 启动 TIM4 的 PWM 输出
}            

