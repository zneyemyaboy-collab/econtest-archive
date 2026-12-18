#include "sys.h"

/**
 * @brief       判断I_Cache是否打开
 * @param       无
 * @retval      返回值:0 关闭，1 打开
 */
uint8_t get_icahce_sta(void)
{
    /* G4系列没有I-Cache，直接返回0 */
    return 0;
}

/**
 * @brief       判断D_Cache是否打开
 * @param       无
 * @retval      返回值:0 关闭，1 打开
 */
uint8_t get_dcahce_sta(void)
{
    /* G4系列没有D-Cache，直接返回0 */
    return 0;
}

/**
 * @brief       设置中断向量表偏移地址
 * @param       baseaddr: 基址
 * @param       offset: 偏移量
 * @retval      无
 */
void sys_nvic_set_vector_table(uint32_t baseaddr, uint32_t offset)
{
    /* 设置NVIC的向量表偏移寄存器,VTOR低7位保留,即[6:0]保留 */
    SCB->VTOR = baseaddr | (offset & (uint32_t)0xFFFFFF80);
}

/**
 * @brief       执行: WFI指令(执行完该指令进入低功耗状态, 等待中断唤醒)
 * @param       无
 * @retval      无
 */
void sys_wfi_set(void)
{
    __ASM volatile("wfi");
}

/**
 * @brief       关闭所有中断(但是不包括fault和NMI中断)
 * @param       无
 * @retval      无
 */
void sys_intx_disable(void)
{
    __ASM volatile("cpsid i");
}

/**
 * @brief       开启所有中断
 * @param       无
 * @retval      无
 */
void sys_intx_enable(void)
{
    __ASM volatile("cpsie i");
}

/**
 * @brief       设置栈顶地址
 * @note        左侧的红X, 属于MDK误报, 实际是没问题的
 * @param       addr: 栈顶地址
 * @retval      无
 */
void sys_msr_msp(uint32_t addr)
{
    __set_MSP(addr);        /* 设置栈顶地址 */
}

/**
 * @brief       使能STM32H7的L1-Cache, 同时开启D cache的强制透写
 * @param       无
 * @retval      无
 */
void sys_cache_enable(void)
{
    /* G4系列没有Cache，空实现 */
    /* 保持函数名不变，但不执行任何操作 */
}

/**
 * @brief       时钟设置函数
 * @param       plln: PLL1倍频系数(PLL倍频), 取值范围: 8~86 (G4).
 * @param       pllm: PLL1预分频系数(进PLL之前的分频), 取值范围: 1~8 (G4).
 * @param       pllp: PLL1的p分频系数(PLL之后的分频), 分频后作为系统时钟, 取值范围: 2~8 (G4使用PLLR).
 * @param       pllq: PLL1的q分频系数(PLL之后的分频), 取值范围: 2~8 (G4).
 * @note        G4系列PLL配置与H7不同，但保持函数接口不变
 * @retval      错误代码: 0, 成功; 1, 错误;
 */
uint8_t sys_stm32_clock_init(uint32_t plln, uint32_t pllm, uint32_t pllp, uint32_t pllq)
{
    HAL_StatusTypeDef ret = HAL_OK;
    RCC_ClkInitTypeDef rcc_clk_init_handle;
    RCC_OscInitTypeDef rcc_osc_init_handle;

    /* G4系列电源配置 */
    __HAL_RCC_PWR_CLK_ENABLE();
    
    /* G4使用不同的电压缩放配置 */
    HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1);
    
    /* 简单的延时等待电压稳定 */
    for(volatile uint32_t i = 0; i < 1000; i++);

    /* 使能HSE，并选择HSE作为PLL时钟源 */
    rcc_osc_init_handle.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    rcc_osc_init_handle.HSEState = RCC_HSE_ON;
    rcc_osc_init_handle.HSIState = RCC_HSI_OFF;
    rcc_osc_init_handle.LSIState = RCC_LSI_OFF;
    rcc_osc_init_handle.LSEState = RCC_LSE_OFF;
    rcc_osc_init_handle.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    
    /* G4系列PLL配置 - 使用简化配置 */
    rcc_osc_init_handle.PLL.PLLState = RCC_PLL_ON;
    rcc_osc_init_handle.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    rcc_osc_init_handle.PLL.PLLN = plln;
    rcc_osc_init_handle.PLL.PLLM = pllm;
    rcc_osc_init_handle.PLL.PLLR = pllp;  /* G4使用PLLR作为系统时钟分频 */
    rcc_osc_init_handle.PLL.PLLQ = pllq;
    rcc_osc_init_handle.PLL.PLLP = 7;     /* G4中PLLP固定为7 */
    
    /* 移除G4不支持的PLL配置字段 */
    
    ret = HAL_RCC_OscConfig(&rcc_osc_init_handle);
    if (ret != HAL_OK)
    {
        return 1;
    }

    /*
     *  G4系列时钟配置
     */
    rcc_clk_init_handle.ClockType = (RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_HCLK | 
                                    RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2);

    rcc_clk_init_handle.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    rcc_clk_init_handle.AHBCLKDivider = RCC_SYSCLK_DIV1;
    rcc_clk_init_handle.APB1CLKDivider = RCC_HCLK_DIV1; 
    rcc_clk_init_handle.APB2CLKDivider = RCC_HCLK_DIV1; 
    
    /* 根据系统频率设置正确的Flash延迟 */
    uint32_t sysclk_freq = HAL_RCC_GetSysClockFreq();
    uint32_t flash_latency;
    
    if (sysclk_freq <= 16000000)
        flash_latency = FLASH_LATENCY_0;
    else if (sysclk_freq <= 32000000)
        flash_latency = FLASH_LATENCY_1;
    else if (sysclk_freq <= 48000000)
        flash_latency = FLASH_LATENCY_2;
    else if (sysclk_freq <= 64000000)
        flash_latency = FLASH_LATENCY_3;
    else
        flash_latency = FLASH_LATENCY_4;

    ret = HAL_RCC_ClockConfig(&rcc_clk_init_handle, flash_latency);
    if (ret != HAL_OK)
    {
        return 1;
    }

    /* 使能系统配置时钟 */
    __HAL_RCC_SYSCFG_CLK_ENABLE();
    
    return 0;
}

#ifdef  USE_FULL_ASSERT

/**
 * @brief       当编译提示出错的时候此函数用来报告错误的文件和所在行
 * @param       file：指向源文件
 * @param       line：指向在文件中的行数
 * @retval      无
 */
void assert_failed(uint8_t *file, uint32_t line)
{ 
    while (1)
    {
    }
}
#endif
