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
float32_t cos_vol,sin_vol;
float32_t duty=0.80f;

uint32_t adc1=0;
uint32_t adc2=0;
uint32_t adc3=0;

float32_t us=0, us_rms=0, us_out=0, iL=0, iL_rms=0, iF=0, iF_rms=0;

#define ADC_BUFFER_SIZE 1

uint32_t ADC1_Data[ADC_BUFFER_SIZE] = {0};
uint32_t ADC2_Data[ADC_BUFFER_SIZE] = {0};
uint32_t ADC3_Data[ADC_BUFFER_SIZE] = {0};

float error;
float Kp = 4.0f;//比例系数
float IRPT_OUT[400];
float IRPT_ERROR[400];

RPT_t iL_RPT;               //重复控制器

SOGI_PLL_DATA_DEF SOGI_PLL; //锁相环

IIRStructure iL_IIR, iL_d_IIR, iL_q_IIR, RPT_IIR;  //二阶低通滤波器

PID_CONTROLLER iF_PID;

uint32_t count=0;

const float iLNum[3] = {6.16165760428891e-07f, 1.23233152085778e-06f, 6.16165760428891e-07f};
const float iLDen[2] = {-1.99777855944293f, 0.997781024105973f};

const float RPTNum[3] = {0.013358f, 0.026716f, 0.013358f};
const float RPTDen[2] = {-1.64746f, 0.70076f};

float iL_cos_IIR,iL_sin_IIR;
float iL_cos,iL_sin;
float iL1,iL1_before;//有效值的2倍根号2分之一

float my_theta=0.f;
uint16_t Hmax = 1;
uint16_t i = 0;

float iL_cos=0, iL_cos_filtered=0, i_p=0;
float iL_sin=0, iL_sin_filtered=0, i_q=0;
float i_h_ref=0, i_f=0;

uint16_t APF_Flag=0, PLL_Locked=0;

static float soft_start = 0.0f;
static uint8_t grid_connected = 0;

hLP_Filter LPF;
/***************************主函数区*****************************/
int main(void)
{
    System_Init();
	
	MX_CORDIC_Init();        /* 初始化CORDIC - 三角函数硬件加速器 */
	
	GPIO_Test_Init();

    Rpt_Init(&iL_RPT, 400, 6.0f, 3.2f, IRPT_OUT, IRPT_ERROR, 50.0f);
//	Repetitive_Control_Init();
	sogi_pll_init(&SOGI_PLL, 50.0f, 0.00005f);
		
//	IIR2nd_Init(&iL_d_IIR, iLNum, iLDen);
//	IIR2nd_Init(&iL_q_IIR, iLNum, iLDen);
	
	IIR2nd_Init(&iL_IIR, iLNum, iLDen);
	
//	IIR2nd_Init(&RPT_IIR, RPTNum, RPTDen);

	IIR2nd_Gain_Init(&RPT_IIR, RPTNum, RPTDen, 0.7f);
//	PI_d_init(&iF_PID);
	
	LPF.tao = 0.81f;
	while (1)//主界面->显示参数
    {	
		Key_val = KEY_Scan(0);	
		if(Key_val == KEY1_PRES && Mode < 3)
		{
			Mode++;
		}
		else if(Key_val == KEY5_PRES && Mode > 0)
		{
			Mode--;
		}
		else if(Key_val == KEY3_PRES)
		{
			Hmax++;
		}
		else if(Key_val == KEY4_PRES)
		{
			Hmax--;
		}
		LCD_Show();
	}
}

void LCD_Show(void)
{	
	LCD_printf(10, line1, BLACK, WHITE, 12, 0, "us_rms: %.3f", us_rms);	
	LCD_printf(10, line2, BLACK, WHITE, 12, 0, "iL_rms: %.3f", iL_rms);
	LCD_printf(10, line3, BLACK, WHITE, 12, 0, "iF_rms: %.3f", iF_rms);	
	LCD_printf(10, line4, BLACK, WHITE, 12, 0, "PLL_freq: %.2f", -SOGI_PLL.pll_freq_out);
	LCD_printf(10, line5, BLACK, WHITE, 12, 0, "PLL_Lock: %d", PLL_Locked);
	LCD_printf(10, line6, BLACK, WHITE, 12, 0, "Mode: %d", Mode);
		LCD_printf(10, line7, BLACK, WHITE, 12, 0, "er: %f", error);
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
	
	MX_DAC1_Init();
	HAL_DAC_Start(&hdac1, DAC_CHANNEL_2);
	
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
}

/***************************中断服务*****************************/
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
	if (htim->Instance == TIM3) 
	{	  	
		iL = (ADC1_Data[count] * 0.0002442002f - 0.5f) * 17.37014f / 2.22f * 2.07f;                 //采集负载电流，经过锁相放大法输出补偿电流环的给定值
		iL_rms = cac_rms_iL(iL);
		
		iF = (ADC2_Data[count] * 0.0002442002f - 0.5f) * 55.4553f;                   //采集补偿电流瞬时值，实现闭环控制
		iF_rms = cac_rms_iF(iF);
		
		us = (ADC3_Data[count] * 0.0002442002f - 0.5f) * 131.33f;                 //采集网侧电压，经过锁相环输出电网相位
		us_rms = cac_rms_us(us);
		
		if(++count >= ADC_BUFFER_SIZE) {count = 0;}                                 //采样缓冲区+1
		
		spll_sogi_func(&SOGI_PLL, us);                                              //锁相环，输出电网交流相位
		
		float iL_filter = IIR2nd_Calc(&iL_IIR, iL * arm_cos_f32(SOGI_PLL.theta));   //二阶低通滤波
		
		float iL_amplitude = iL_filter * 2.0f;                                      
		
		float iL_H1 = iL_amplitude * arm_cos_f32(SOGI_PLL.theta);                   //基波分量
				
//		float iL_d = iL * arm_cos_f32(SOGI_PLL.theta);
//		float iL_q = iL * arm_sin_f32(SOGI_PLL.theta);		
//		float iL_d_filtered = IIR2nd_Calc(&iL_d_IIR, iL_d);
//		float iL_q_filtered = IIR2nd_Calc(&iL_q_IIR, iL_q);		
//		arm_sqrt_f32(iL_d_filtered * iL_d_filtered + iL_q_filtered * iL_q_filtered, &iL1_before);
//		float iL_Amplitude = 2 * iL1_before;
						
		float iF_ref = iL - iL_H1;                                                 //补偿电流 = -谐波分量 = 基波分量 - 负载电流
	
		if(fabs(-SOGI_PLL.pll_freq_out - 50.0f) > 4.0f)        // 锁相检查
		{ PLL_Locked = 0; }else{ PLL_Locked = 1;}

		if(Mode == 0)
		{
				HAL_HRTIM_WaveformOutputStop(&hhrtim1, HRTIM_OUTPUT_TE1|HRTIM_OUTPUT_TE2);
				HAL_HRTIM_WaveformOutputStop(&hhrtim1, HRTIM_OUTPUT_TF1|HRTIM_OUTPUT_TF2);
		}
//		else if(Mode == 1)                                      //并网前预同步
//		{			
//			float Ub_sync = 0.1f * arm_cos_f32(SOGI_PLL.theta);
//			
//			HAL_HRTIM_WaveformOutputStart(&hhrtim1,HRTIM_OUTPUT_TE1|HRTIM_OUTPUT_TE2);
//			HAL_HRTIM_WaveformOutputStart(&hhrtim1,HRTIM_OUTPUT_TF1|HRTIM_OUTPUT_TF2);

//			HRTIM1->sTimerxRegs[HRTIM_TIMERINDEX_TIMER_F].CMP1xR = (0.5 + 0.001f * Ub_sync) * 34000;
//			HRTIM1->sTimerxRegs[HRTIM_TIMERINDEX_TIMER_E].CMP1xR = (0.5 + 0.001f * Ub_sync) * 34000;
//		}
		else if(Mode == 1)                                 //APF开启并网
		{
//			if(PLL_Locked == 0)                            //锁相环失锁, 并网失败, 停止补偿
//			{
//				HAL_HRTIM_WaveformOutputStop(&hhrtim1, HRTIM_OUTPUT_TE1|HRTIM_OUTPUT_TE2);
//				HAL_HRTIM_WaveformOutputStop(&hhrtim1, HRTIM_OUTPUT_TF1|HRTIM_OUTPUT_TF2);
//			}
//			else
//			{					
				HAL_HRTIM_WaveformOutputStart(&hhrtim1,HRTIM_OUTPUT_TE1|HRTIM_OUTPUT_TE2);
				HAL_HRTIM_WaveformOutputStart(&hhrtim1,HRTIM_OUTPUT_TF1|HRTIM_OUTPUT_TF2);

				error = iF_ref - iF;
			
				float p_out = error * Kp;                                   //比例控制
			
				if(p_out>8.0f) {p_out = 8.0f;}
				else if(p_out<-8.f) {p_out = -8.0f;}                        //比例限幅

				float rpt_out = Rpt_Calc(&iL_RPT, error);                   //重复控制器
				
				LP_Run(&LPF, rpt_out);                                      //低通滤波
				float Ub = (p_out + LPF.out + us) / 48.0f;                  //调制波
			
				if(Ub > 0.95f) Ub = 0.95f;                                  //调制限幅
				if(Ub < -0.95f) Ub = -0.95f;

				HRTIM1->sTimerxRegs[HRTIM_TIMERINDEX_TIMER_F].CMP1xR = (0.5f + 0.5f * Ub) * 34000;
				HRTIM1->sTimerxRegs[HRTIM_TIMERINDEX_TIMER_E].CMP1xR = (0.5f + 0.5f * Ub) * 34000;
//			}
		}
		HAL_DAC_SetValue(&hdac1, DAC_CHANNEL_2, DAC_ALIGN_12B_R, 2047 + 2048 * (iF_ref / 16.0452f));      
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
//  SCB->CPACR |= ((3 << 10*2) | (3 << 11*2));  // CPACR register
	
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