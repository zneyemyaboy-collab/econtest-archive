/************************************************
STM32H743 裸机开发
          HAL库版本
作者：ZhouA  VERSION 1.0
************************************************/
#include "svpwm.h"

/**************************************定时器初始化***************************************/
uint32_t svpwm_arr = 12500-1;
uint8_t  svpwm_flag=0;

TIM_HandleTypeDef svpwm_timer;                 // 定义定时器8句柄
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
    svpwm_GPIO.Pull = GPIO_PULLDOWN;                               // 下拉
    svpwm_GPIO.Speed = GPIO_SPEED_FREQ_HIGH;                       // 高速
    svpwm_GPIO.Alternate = GPIO_AF3_TIM8;                          // 选择 TIM8 的复用功能
    HAL_GPIO_Init(GPIOA, &svpwm_GPIO);                             // 初始化 GPIOA
    svpwm_GPIO.Pin = GPIO_PIN_0 | GPIO_PIN_1;
    HAL_GPIO_Init(GPIOB, &svpwm_GPIO);                             // 初始化 GPIOB
    svpwm_GPIO.Pin = GPIO_PIN_6 | GPIO_PIN_7 | GPIO_PIN_8;
    HAL_GPIO_Init(GPIOC, &svpwm_GPIO);                             // 初始化 GPIOC

    // 初始化定时器
    svpwm_timer.Instance = TIM8;                                                    // 定时器8 
    svpwm_timer.Init.Prescaler = 0;                                               // 定时器分频 
    svpwm_timer.Init.CounterMode = TIM_COUNTERMODE_UP;                              // 递增计数模式 
    svpwm_timer.Init.Period = svpwm_arr;                                                  // 自动重装载值 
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

    // 启动PWM通道
    svpwm_off();
}

void svpwm_off()
{
	 // 关闭PWM通道
	 svpwm_flag=0;
	 __HAL_TIM_MOE_DISABLE(&svpwm_timer);
	 HAL_TIM_PWM_Stop(&svpwm_timer, TIM_CHANNEL_1);
	 HAL_TIM_PWM_Stop(&svpwm_timer, TIM_CHANNEL_2);
	 HAL_TIM_PWM_Stop(&svpwm_timer, TIM_CHANNEL_3);
	 HAL_TIMEx_PWMN_Stop(&svpwm_timer, TIM_CHANNEL_1);
	 HAL_TIMEx_PWMN_Stop(&svpwm_timer, TIM_CHANNEL_2);
	 HAL_TIMEx_PWMN_Stop(&svpwm_timer, TIM_CHANNEL_3);	
}

void svpwm_on()
{
	 // 启动PWM通道 
	 __HAL_TIM_MOE_ENABLE(&svpwm_timer);
	 HAL_TIM_PWM_Start(&svpwm_timer, TIM_CHANNEL_1);
	 HAL_TIM_PWM_Start(&svpwm_timer, TIM_CHANNEL_2);
	 HAL_TIM_PWM_Start(&svpwm_timer, TIM_CHANNEL_3);
	 HAL_TIMEx_PWMN_Start(&svpwm_timer, TIM_CHANNEL_1);
	 HAL_TIMEx_PWMN_Start(&svpwm_timer, TIM_CHANNEL_2);
	 HAL_TIMEx_PWMN_Start(&svpwm_timer, TIM_CHANNEL_3);
	 svpwm_flag=1;
}

TIM_HandleTypeDef tim3_handle;                    // 定义定时器句柄

// Timer3 中断配置函数
void INT_TIM3_Config(void) 
{
    TIM_ClockConfigTypeDef sClockSourceConfig;        // 定义时钟源配置结构体
    TIM_MasterConfigTypeDef sMasterConfig;            // 定义主从模式配置结构体

    __HAL_RCC_TIM3_CLK_ENABLE();                      // 使能 TIM3 时钟

    tim3_handle.Instance = TIM3;                                         // 设置定时器实例为 TIM3
    tim3_handle.Init.Prescaler = 0;                                      // 设置预分频器值
    tim3_handle.Init.CounterMode = TIM_COUNTERMODE_UP;                   // 设置计数模式为向上计数
    tim3_handle.Init.Period = svpwm_arr;                                 // 设置自动重装载值
    tim3_handle.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;             // 设置时钟分频
    tim3_handle.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE; // 禁用自动重装载预装载
    HAL_TIM_Base_Init(&tim3_handle);                                     // 初始化定时器

    sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;           // 设置时钟源为内部时钟
    HAL_TIM_ConfigClockSource(&tim3_handle, &sClockSourceConfig);        // 配置时钟源

    sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;                  // 设置主输出触发为复位
    sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;         // 禁用主从模式
    HAL_TIMEx_MasterConfigSynchronization(&tim3_handle, &sMasterConfig); // 配置主从模式同步

    HAL_NVIC_SetPriority(TIM3_IRQn, 1, 1);            // 设置中断优先级
    HAL_NVIC_EnableIRQ(TIM3_IRQn);                    // 使能 TIM3 中断

    HAL_TIM_Base_Stop_IT(&tim3_handle);              // 启动定时器中断
}

void Timer3_Start(void)
{
	  HAL_TIM_Base_Start_IT(&tim3_handle);              // 启动定时器中断
}

//中断处理函数
void TIM3_IRQHandler(void)
{
    HAL_TIM_IRQHandler(&tim3_handle);
}

/*********************************************核心算法********************************************/
float U_alpha,U_beta,svpwm_Theta;
float T_halfsample=1.0/32000.0;   // 半周期时间，16kHz的PWM频率
float counterfrequency=200000000; // 计数频率，系统时钟频率200MHz
float U_max=40;                   // 最大电压
uint16_t  *switchtime[3];

//开环
void svpwm(void)
{
    // 计算所在扇区
		uint8_t sector = svpwm_Theta / _PIdiv3;
		// 计算参考电压的幅值
	  float U_ref = hypotf(U_alpha, U_beta);

		// 如果参考电压超过最大值，则限制在最大值
		if (U_ref > U_max)
		{
			U_ref = U_max;
		}

			// 计算参考电压的角度
		float angle = svpwm_Theta - (sector * _PIdiv3);
		// 计算参考电压的百分比
		float U_ref_percent = (_SQRT3) * (U_ref / _U_DC);
		// 计算各时间段
		float t_1 = U_ref_percent * sinf(_PIdiv3 - angle) * T_halfsample;
		float t_2 = U_ref_percent * sinf(angle) * T_halfsample;
		float t_0 = T_halfsample - t_1 - t_2;
		float t_0_half = t_0 / 2;

		/* 定时器中断的开关时间值 */
		/* 上桥臂开关 */
		uint16_t ontime_t_0_half = (t_0_half)*counterfrequency;
		uint16_t ontime_value_1 = (t_0_half + t_1) * counterfrequency;
		uint16_t ontime_value_2 = (t_0_half + t_2) * counterfrequency;
		uint16_t ontime_value_3 = (t_0_half + t_1 + t_2) * counterfrequency;

		switch (sector)
		{
				/*					上桥臂开关时间分配			*/

				/* 扇区1 */
				case 0:
					switchtime[0] = &ontime_t_0_half;
					switchtime[1] = &ontime_value_1;
					switchtime[2] = &ontime_value_3;
					break;

				/* 扇区2 */
				case 1:
					switchtime[0] = &ontime_value_2;
					switchtime[1] = &ontime_t_0_half;
					switchtime[2] = &ontime_value_3;
					break;

				/* 扇区3 */
				case 2:
					switchtime[0] = &ontime_value_3;
					switchtime[1] = &ontime_t_0_half;
					switchtime[2] = &ontime_value_1;
					break;

				/* 扇区4 */
				case 3:
					switchtime[0] = &ontime_value_3;
					switchtime[1] = &ontime_value_2;
					switchtime[2] = &ontime_t_0_half;
					break;

				/* 扇区5 */
				case 4:
					switchtime[0] = &ontime_value_1;
					switchtime[1] = &ontime_value_3;
					switchtime[2] = &ontime_t_0_half;
					break;

				/* 扇区6 */
				case 5:
					switchtime[0] = &ontime_t_0_half;
					switchtime[1] = &ontime_value_3;
					switchtime[2] = &ontime_value_2;
					break;
			}
}
