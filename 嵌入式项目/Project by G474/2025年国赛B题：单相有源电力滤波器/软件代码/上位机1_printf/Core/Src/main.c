#include "main.h"

/***************************函数声明*****************************/
void System_Init(void);
void SystemClock_Config(void);
void LCD_Show(void);

/***************************变量定义*****************************/
uint16_t  EncoderNum=0, KeyNum=0, Mode=0, Key_val=0;    //外部控制参数

extern uint16_t adc1_value, adc1_offset;
extern uint16_t adc2_value, adc2_offset;
extern uint16_t adc3_value, adc3_offset;

float32_t Add_theta=value_2pi/400;   //角度增量
float32_t theta=0;                   //角度
float32_t cos_vol;
float32_t duty=0.85f;

uint32_t adc1=0;
uint32_t adc2=0;
uint32_t adc3=0;

float32_t us=0, us_rms=0, us_out=0, iL=0, iL_rms=0, iF=0, iF_rms=0;
float32_t i_ref=1.0;
uint8_t out=0,close_out=1;

#define ADC_BUFFER_SIZE 2000

uint32_t ADC1_Data[ADC_BUFFER_SIZE] = {0};
uint32_t ADC2_Data[ADC_BUFFER_SIZE] = {0};
uint32_t ADC3_Data[ADC_BUFFER_SIZE] = {0};

#define sample_num 400                    // 每周期采样400点
#define harmonics_num 5                  // 分析0-9次谐波(实际1-10次)

float IL_m_1[sample_num];                // 电流采样数据缓冲
float IL_Re[harmonics_num], IL_Im[harmonics_num];  // DFT实部虚部
float IL_m[harmonics_num];                // 谐波幅值
float H[harmonics_num];                   // 谐波百分比

volatile uint16_t sample_idx = 0;         // 采样点索引
volatile uint8_t sample_ready = 0;        // 采样完成标志
volatile uint16_t display_idx = 0;        // 显示索引

#define COS_TABLE_SIZE  400
float cos_table[COS_TABLE_SIZE];

/***************************主函数区*****************************/

/*============================================================================
 * @brief  DFT谐波计算 (50Hz周期调用)
 * @note   基于400点采样，计算0-9次谐波
 *============================================================================*/
void DFT_Calc(void)
{
    if (!sample_ready) return;           // 等待采样完成

    sample_ready = 0;                    // 清除标志

    /* ========== 第一步：清零谐波实部虚部 ========== */
    for (int n = 0; n < harmonics_num; n++) 
	{
        IL_Re[n] = 0;
        IL_Im[n] = 0;
    }

    /* ========== 第二步：DFT计算各次谐波 ========== */
    for (int i = 0; i < sample_num; i++) 
	{
        float sample = IL_m_1[i];        // 取电流采样值

        for (int n = 0; n < harmonics_num; n++) 
		{
            float angle = 2.0f * PI * i * (1 + n) / sample_num;
            IL_Re[n] += sample * arm_cos_f32(angle);
            IL_Im[n] += sample * arm_sin_f32(angle);
        }
    }

    /* ========== 第三步：计算幅值 + 指数滑动平均 ========== */
    for (int n = 0; n < harmonics_num; n++) 
	{
        float magnitude = sqrtf(IL_Re[n] * IL_Re[n] + IL_Im[n] * IL_Im[n]);
		magnitude = magnitude / sample_num;		
        IL_m[n] = 0.1f * magnitude + 0.9f * IL_m[n];  // 平滑滤波
    }

    /* ========== 第四步：计算谐波百分比 ========== */
    float base = (IL_m[0] > 0.001f) ? IL_m[0] : 0.001f;  // 防止除零
    for (int n = 0; n < harmonics_num; n++) 
	{
        H[n] = 100.0f * IL_m[n] / base;   // 各次谐波占基波百分比
    }
}

/* 初始化表格 */
void Cos_Table_Init(void)
{
    for (int i = 0; i < COS_TABLE_SIZE; i++)
    {
        float angle = 2.0f * PI * i / COS_TABLE_SIZE;
        cos_table[i] = arm_cos_f32(angle);
    }
}

static inline float Cos_Lookup(float theta)
{
    /* 将theta映射到表索引 */
    uint16_t idx = (uint16_t)(theta * COS_TABLE_SIZE / (2.0f * PI)) % COS_TABLE_SIZE;
    return cos_table[idx];
}

int main(void)
{
    System_Init();
	
	GPIO_Test_Init();
	
	Cos_Table_Init();
	
	while (1)//主界面->显示参数
    {	
		Key_val = KEY_Scan(0);	
		if(Key_val == KEY1_PRES && Mode < 1)
		{
			Mode++;
		}
		if(Key_val == KEY5_PRES && Mode > 0)
		{
			Mode--;
		}
		
//		if(Key_val == KEY3_PRES)
//		{
//			out = 0;
//		}
//		else if(Key_val == KEY4_PRES)
//		{
//			out = 1;
//		}
//		if(Key_val == KEY2_PRES)
//		{
//			close_out%=2;
//			close_out++;
//		}
		
        switch (Mode) 
		{
            case 0: LCD_Show(); break;           // 参数显示
            case 1: LCD_UI_WaveForm(); break;    // 波形显示
        }
	}
}

void LCD_Show(void)
{
	LCD_printf(1,line1,BLACK,WHITE,12,0,"======= Digit =======");
	
        LCD_printf(10, line2, BLACK, WHITE, 12, 0, "us_rms: %.3f", us_rms);
        LCD_printf(10, line3, BLACK, WHITE, 12, 0, "iL_rms: %.3f", iL_rms);
//		LCD_printf(10, line4, BLACK, WHITE, 12, 0, "iF_rms: %.3f", iF_rms);

        LCD_printf(10, line5, BLACK, WHITE, 12, 0, "H2: %.1f%%   ", H[1]);
        LCD_printf(10, line6, BLACK, WHITE, 12, 0, "H3: %.1f%%   ", H[2]);
        LCD_printf(10, line7, BLACK, WHITE, 12, 0, "H4: %.1f%%   ", H[3]);
        LCD_printf(10, line8, BLACK, WHITE, 12, 0, "H5: %.1f%%   ", H[4]);
	
//	LCD_printf(10,line8+20,BLACK,WHITE,12,0,"mode: %d  close: %d ",Mode,close_out);
}
/****************************初始化******************************/
void System_Init(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();	
	LCD_Init();
	LCD_Fill(0,0,LCD_W,LCD_H,WHITE);
	KEY_Init();
//	MX_USART1_UART_Init(115200);
	
//	MX_DAC1_Init();
//	HAL_DAC_Start(&hdac1, DAC_CHANNEL_1);
	
	MX_HRTIM1_Init();

//	MX_TIM1_Init(8500 - 1);
	
	MX_TIM3_Init(50 - 1);  
	MX_TIM6_Init(50 - 1);	
	
	MX_DMA_Init();
	MX_ADC1_Init();
	MX_ADC2_Init();
	MX_ADC3_Init();
	
	HAL_ADC_Start_DMA(&hadc1, ADC1_Data, ADC_BUFFER_SIZE);
	HAL_ADC_Start_DMA(&hadc2, ADC2_Data, ADC_BUFFER_SIZE);
	HAL_ADC_Start_DMA(&hadc3, ADC3_Data, ADC_BUFFER_SIZE);
	
	HAL_TIM_Base_Start(&htim6);		
	HAL_TIM_Base_Start_IT(&htim3); 	
	
	/* 初始化谐波数组 */
    for (int i = 0; i < harmonics_num; i++) 
	{
        IL_m[i] = 0;
        H[i] = 0;
    }

    /* 初始化IL_m_1数组 */
    for (int i = 0; i < sample_num; i++) 
	{
        IL_m_1[i] = 0;
    }
}

/***************************中断服务*****************************/
uint32_t count=0;
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
	if (htim->Instance == TIM3) 
	{	  		
		theta += Add_theta;
        if (theta >= value_2pi) theta = 0;
        cos_vol = arm_cos_f32(theta);		

		adc2 = ADC2_Data[count];
		iL = adc2 * 0.0002442002f ;

		IL_m_1[sample_idx] = iL - 0.5f;
		
//		adc3 = ADC3_Data[count];
//		iF = adc3 * 0.0002442002f;
//		iF_rms = cac_rms_iF(iF - 0.5f);

		if(Mode == 0)//参数显示模式
		{
			if(out == 0)
			{
				adc1 = ADC1_Data[count];
				us = adc1 * 0.0002442002f;
				us_rms = cac_rms_us(us - 0.5f) * 131.525f; 
			}
			iL_rms = cac_rms_iL(iL - 0.5f) * 16.0452f / 2.845f * 5.6961f / 3.94f * 2.0021f;
		}
		
		if(count >= ADC_BUFFER_SIZE)
		{
			count = 0;
		}
		sample_idx++;
		
		if (sample_idx >= sample_num)
		{
			sample_idx = 0;
			sample_ready = 1;
			DFT_Calc();                    // 执行DFT计算
		}

//		if(out == 1)//spwm输出
//		{
//			theta += Add_theta;
//            if (theta >= value_2pi) theta = 0;
//            cos_vol = arm_math_cos(theta);		
//			
//			if(close_out == 2)//spwm输出闭环
//			{
//			}
//			SPWM1_Out(duty, cos_vol);
//			SPWM2_Out(duty, -cos_vol);
//		}

//		HAL_DAC_SetValue(&hdac1, DAC_CHANNEL_1, DAC_ALIGN_12B_R, 2047 + 2048 * cos_vol);
//		
		/* 填充DFT采样缓冲区 */
		count++;
	}
}

/***************************中断回调*****************************/
void TIM3_IRQHandler(void)
{
  HAL_TIM_IRQHandler(&htim3);
}

/***************************错误处理***************************/
void Error_Handler(void)
{
	while(1) 
	{
		HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_0); // 闪烁LED
		HAL_Delay(1000);
	}
}

void SystemClock_Config(void)
{
//  Enable_FPU_FullSpeed();//启用FPU全访问
	
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /* 配置调压器为Scale 1模式，以支持最高频率 */
  HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1);

  /* 振荡器配置 */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;                  // 启用外部高速时钟
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;              // 启用PLL
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;      // PLL源为HSE
  RCC_OscInitStruct.PLL.PLLM = RCC_PLLM_DIV2;               // HSE分频: 8MHz / 2 = 4MHz
  RCC_OscInitStruct.PLL.PLLN = 85;                          // PLL倍频: 4MHz * 85 = 340MHz
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;               // PLLP分频: 340MHz / 2 = 170MHz
  RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;               // 其他PLL输出分频（根据需要调整）
  RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /* 时钟树配置 */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;  // 系统时钟源为PLL
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;         // AHB时钟 = 170MHz
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;          // APB1时钟 = 170MHz
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;          // APB2时钟 = 170MHz

  /* 配置FLASH延迟为5个周期，以匹配170MHz主频 */
  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
}


