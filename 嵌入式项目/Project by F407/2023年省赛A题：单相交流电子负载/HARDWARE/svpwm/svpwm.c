/************************************************
STM32H743 裸机开发
          HAL库版本
作者：ZhouA  VERSION 1.0
************************************************/
#include "svpwm.h"

/**************************************定时器初始化***************************************/
uint32_t svpwm_arr = 8400-1;
uint8_t  svpwm_flag=0;
float32_t svpwm_AddTheta=2*M_PI/320;
		
// SVPWM初始化
  void SVPWM_Init() 
{
    GPIO_InitTypeDef  GPIO_InitStructure;
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    TIM_OCInitTypeDef TIM_OCStruct;
    TIM_BDTRInitTypeDef TIM_BDTRStruct;

    // 使能定时器1和GPIO时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM8, ENABLE);
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA | RCC_AHB1Periph_GPIOB | RCC_AHB1Periph_GPIOC, ENABLE);

    // 将GPIO引脚复用为定时器功能
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource7, GPIO_AF_TIM8);
    GPIO_PinAFConfig(GPIOB, GPIO_PinSource0, GPIO_AF_TIM8);
	  GPIO_PinAFConfig(GPIOB, GPIO_PinSource1, GPIO_AF_TIM8);
    GPIO_PinAFConfig(GPIOC, GPIO_PinSource6, GPIO_AF_TIM8);
    GPIO_PinAFConfig(GPIOC, GPIO_PinSource7, GPIO_AF_TIM8);
	  GPIO_PinAFConfig(GPIOC, GPIO_PinSource8, GPIO_AF_TIM8);

    // 配置GPIO引脚
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_7; 
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF; 
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP; 
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_DOWN;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
		GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1;
		GPIO_Init(GPIOB, &GPIO_InitStructure);
		GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6 | GPIO_Pin_7 | GPIO_Pin_8; 
		GPIO_Init(GPIOC, &GPIO_InitStructure);
		
    // 定时器基本配置
		TIM_DeInit(TIM8);
    TIM_TimeBaseStructure.TIM_Prescaler = 1-1;      //定时器分频
    TIM_TimeBaseStructure.TIM_Period = svpwm_arr-1;         //自动重装载值
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up; //向上计数模式
    TIM_TimeBaseInit(TIM8, &TIM_TimeBaseStructure);
    TIM_ITConfig(TIM8,TIM_IT_Update,ENABLE);
		
    // PWM通道配置
    TIM_OCStruct.TIM_OCMode = TIM_OCMode_PWM1;
    TIM_OCStruct.TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCStruct.TIM_OutputNState = TIM_OutputNState_Enable;
    TIM_OCStruct.TIM_OCPolarity = TIM_OCPolarity_High;     //互补输出比较极性高
    TIM_OCStruct.TIM_OCNPolarity = TIM_OCPolarity_High;    //输出比较极性高
    TIM_OCStruct.TIM_OCIdleState = TIM_OCIdleState_Reset;  //当MOE=0重置输出比较空闲状态
    TIM_OCStruct.TIM_OCNIdleState = TIM_OCNIdleState_Reset;
    TIM_OCStruct.TIM_Pulse = svpwm_arr/2;     /*占空比*/
    TIM_OCStruct.TIM_OutputState = TIM_OutputState_Enable;
		TIM_OCStruct.TIM_OutputNState = TIM_OutputNState_Enable;
    TIM_OC1Init(TIM8, &TIM_OCStruct);
    TIM_OC2Init(TIM8, &TIM_OCStruct);
    TIM_OC3Init(TIM8, &TIM_OCStruct);
		TIM_OC1PreloadConfig(TIM8, TIM_OCPreload_Enable); // 预装载
    TIM_OC2PreloadConfig(TIM8, TIM_OCPreload_Enable);
		TIM_OC3PreloadConfig(TIM8, TIM_OCPreload_Enable);
		
    /*自动输出使能，断开，死区时间和锁定配置
     *死区时间计算请参见参考手册*/
    TIM_BDTRStruct.TIM_OSSRState = TIM_OSSRState_Enable;
    TIM_BDTRStruct.TIM_OSSIState = TIM_OSSIState_Enable;
    TIM_BDTRStruct.TIM_LOCKLevel = TIM_LOCKLevel_1;
    TIM_BDTRStruct.TIM_DeadTime = 0x50;
    TIM_BDTRStruct.TIM_Break = TIM_Break_Disable;
    TIM_BDTRStruct.TIM_BreakPolarity = TIM_BreakPolarity_High;
    TIM_BDTRStruct.TIM_AutomaticOutput = TIM_AutomaticOutput_Disable;
    TIM_BDTRConfig(TIM8, &TIM_BDTRStruct);

    // 使能定时器1
    TIM_Cmd(TIM8, ENABLE);
		
	  svpwm_off();   //关闭PWM输出
}

void svpwm_off()
{
	 // 关闭PWM通道
	 svpwm_flag=0;
	 TIM_OC1PreloadConfig(TIM8, TIM_OCPreload_Disable);//预装载
	 TIM_OC2PreloadConfig(TIM8, TIM_OCPreload_Disable);
	 TIM_OC3PreloadConfig(TIM8, TIM_OCPreload_Disable);
	 TIM_CtrlPWMOutputs(TIM8, DISABLE); 	
}

void svpwm_on()
{
	 // 启动PWM通道 
	 TIM_OC1PreloadConfig(TIM8, TIM_OCPreload_Enable);//预装载
	 TIM_OC2PreloadConfig(TIM8, TIM_OCPreload_Enable);
	 TIM_OC3PreloadConfig(TIM8, TIM_OCPreload_Disable);
	 TIM_CtrlPWMOutputs(TIM8, ENABLE); 
	 svpwm_flag=1;
}

/*********************************************核心算法********************************************/
float32_t U_alpha,U_beta,svpwm_Theta; // Theta 
float32_t T_halfsample=1.0/40000.0;   // 半周期时间，20kHz的PWM频率
float32_t counterfrequency=168000000; // 计数频率，系统时钟频率168MHz
float32_t U_max=40;                   // 最大电压
uint16_t  *switchtime[3];

//开环
void svpwm(void)
{
    // 计算所在扇区
    uint8_t sector = (uint8_t)(svpwm_Theta / _PIdiv3);
    if (sector >= 6) sector = 0;  // 防止越界
    
    // 计算参考电压的幅值
    float32_t U_ref = hypotf(U_alpha, U_beta);

    // 限制电压在安全范围内
    if (U_ref > U_max) {
        U_ref = U_max;
    }

    // 计算参考电压的角度(相对于当前扇区)
    float32_t angle = svpwm_Theta - (sector * _PIdiv3);
    
    // 计算各时间段占空比
    float32_t U_ref_percent = (_SQRT3) * (U_ref / _U_DC);
    float32_t t_1 = U_ref_percent * arm_sin_f32(_PIdiv3 - angle) * T_halfsample;
    float32_t t_2 = U_ref_percent * arm_sin_f32(angle) * T_halfsample;
    float32_t t_0 = T_halfsample - t_1 - t_2;
    float32_t t_0_half = t_0 / 2;

    // 转换为定时器计数值
    uint16_t ontime_t_0_half = (uint16_t)(t_0_half * counterfrequency);
    uint16_t ontime_value_1 = (uint16_t)((t_0_half + t_1) * counterfrequency);
    uint16_t ontime_value_2 = (uint16_t)((t_0_half + t_2) * counterfrequency);
    uint16_t ontime_value_3 = (uint16_t)((t_0_half + t_1 + t_2) * counterfrequency);

    // 分配开关时间
    switch (sector) {
        case 0:  // 扇区1
            switchtime[0] = &ontime_t_0_half;
            switchtime[1] = &ontime_value_1;
            switchtime[2] = &ontime_value_3;
            break;

        case 1:  // 扇区2
            switchtime[0] = &ontime_value_2;
            switchtime[1] = &ontime_t_0_half;
            switchtime[2] = &ontime_value_3;
            break;

        case 2:  // 扇区3
            switchtime[0] = &ontime_value_3;
            switchtime[1] = &ontime_t_0_half;
            switchtime[2] = &ontime_value_1;
            break;

        case 3:  // 扇区4
            switchtime[0] = &ontime_value_3;
            switchtime[1] = &ontime_value_2;
            switchtime[2] = &ontime_t_0_half;
            break;

        case 4:  // 扇区5
            switchtime[0] = &ontime_value_1;
            switchtime[1] = &ontime_value_3;
            switchtime[2] = &ontime_t_0_half;
            break;

        case 5:  // 扇区6
            switchtime[0] = &ontime_t_0_half;
            switchtime[1] = &ontime_value_3;
            switchtime[2] = &ontime_value_2;
            break;
            
        default:
            // 错误处理
            switchtime[0] = &ontime_t_0_half;
            switchtime[1] = &ontime_t_0_half;
            switchtime[2] = &ontime_t_0_half;
            break;
    }
}