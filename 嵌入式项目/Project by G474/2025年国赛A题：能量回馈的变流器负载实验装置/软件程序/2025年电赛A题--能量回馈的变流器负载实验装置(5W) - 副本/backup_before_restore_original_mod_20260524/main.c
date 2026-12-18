#include "main.h"

/***************************函数声明*****************************/
void System_Init(void);
void SystemClock_Config(void);
void LCD_Show(void);

/***************************变量定义*****************************/
#define ADC_BUFFER_SIZE 1
#define CONTROL_ISR_FREQ_HZ 20000.0f
#define INV_FREQ_MIN_HZ     20.0f
#define INV_FREQ_MAX_HZ     100.0f
#define INV_FREQ_STEP_HZ    1.0f
#define INV_FREQ_DEFAULT_HZ 50.0f
#define INV_UNIPOLAR_MOD_LIMIT 0.95f
#define INV_LINE_RMS_TO_MOD   1.632993162f

uint32_t ADC1_Data[ADC_BUFFER_SIZE] = {0};
uint32_t ADC2_Data[ADC_BUFFER_SIZE] = {0};
uint32_t ADC3_Data[ADC_BUFFER_SIZE] = {0};
uint32_t ADC4_Data[ADC_BUFFER_SIZE] = {0};
uint32_t ADC5_Data[ADC_BUFFER_SIZE] = {0};

float32_t Uref = 0.00080586f, Iref = 0.00080586f;         //  0.00080586 = 3.3f/4095
int count = 0;

/* 按键交互变量*/
volatile uint16_t Mode = 0;
uint16_t Key_val = 0;
volatile uint16_t DC_AC_OpenLoop = 0, DC_AC_CloseLoop = 0;   
volatile uint16_t AC_DC_OpenLoop = 0, AC_DC_CloseLoop = 0;   

/* SVPWM调制变量*/
SVPWM_T svpwm_inv_t, svpwm_rec_t;
float32_t Uab = 0, Ubc = 0, Uca = 0;
float32_t Ia = 0, Ib = 0, Ic = 0;
float32_t Uab_rms = 0, Ubc_rms = 0, Uca_rms = 0;
float32_t Ia_rms = 0, Ib_rms = 0, Ic_rms = 0;
float32_t V_alpha = 0, V_beta = 0;
float32_t V_alpha_out = 0, V_beta_out = 0, V0 = 0;
float32_t V_unipolar_out = 0.0f;
float32_t Unipolar_ref = 0.0f;
float32_t I_alpha = 0, I_beta = 0;
float32_t I_alpha_out = 0, I_beta_out = 0;
float32_t cos_vol,sin_vol;
float32_t Udc  = 50.0f;
float32_t Uset = 31.5f;
float32_t Iset = 0.4f;
float32_t sin_theta, cos_theta;

/*零序电流变量*/
#define ZERO_KP       2.0f
#define ZERO_V_LIMIT  3.0f
#define ZERO_LPF_A    0.05f

float32_t I0 = 0.0f;
float32_t I0_f = 0.0f;
float32_t I0_rms = 0.0f;
float32_t V0_ctrl = 0.0f;
float32_t K0 = 0.1f;

/* QPR控制器变量*/
QPRController QPR_Controller_U_Alpha, QPR_Controller_U_Beta;
QPRController QPR_Controller_I_Alpha_50HZ,  QPR_Controller_I_Beta_50HZ;
QPRController QPR_Controller_I_Alpha_150HZ, QPR_Controller_I_Beta_150HZ;
QPRController QPR_Controller_I_Alpha_250HZ, QPR_Controller_I_Beta_250HZ;
QPRController QPR_Controller_I0;

SOGI_PLL_DATA_DEF spll_grid;

float32_t Kp = 0.1f;
float32_t Kr = 210;
float32_t gain = 0.09569f;
float32_t gain_2 = -0.45f;
float32_t kp_2 = 1;

/* 步进调频变量*/
float32_t Add_theta;  
float32_t theta = 0;                  
float32_t current_freq = INV_FREQ_DEFAULT_HZ;
volatile float32_t angle = CONTROL_ISR_FREQ_HZ / INV_FREQ_DEFAULT_HZ;

float32_t rude_check_1 = 1.3f; 
float32_t rude_check_2 = 1.1f; 
float32_t rude_check_3 = 0.6f; 
/***************************主函数区*****************************/
static inline float32_t clampf(float32_t x, float32_t min, float32_t max)
{
    if (x < min) return min;
    if (x > max) return max;
    return x;
}

static void Inverter_Freq_Set(float32_t freq_hz)
{
    current_freq = clampf(freq_hz, INV_FREQ_MIN_HZ, INV_FREQ_MAX_HZ);
    angle = CONTROL_ISR_FREQ_HZ / current_freq;
}

static void Inverter_Freq_Step(float32_t step_hz)
{
    Inverter_Freq_Set(current_freq + step_hz);
}

static void Inverter_Output_Start(void)
{
    DC_AC_OpenLoop = 1;
    HAL_HRTIM_WaveformOutputStart(&hhrtim1, HRTIM_OUTPUT_TE1|HRTIM_OUTPUT_TE2);
    HAL_HRTIM_WaveformOutputStart(&hhrtim1, HRTIM_OUTPUT_TA1|HRTIM_OUTPUT_TA2);
    HAL_HRTIM_WaveformOutputStart(&hhrtim1, HRTIM_OUTPUT_TB1|HRTIM_OUTPUT_TB2);
}

static void Inverter_Output_Stop(void)
{
    DC_AC_OpenLoop = 0;
    DC_AC_CloseLoop = 0;
    Unipolar_ThreePhase_Out(0.0f, 0.0f, 1.0f);
    HAL_HRTIM_WaveformOutputStop(&hhrtim1, HRTIM_OUTPUT_TE1|HRTIM_OUTPUT_TE2);
    HAL_HRTIM_WaveformOutputStop(&hhrtim1, HRTIM_OUTPUT_TA1|HRTIM_OUTPUT_TA2);
    HAL_HRTIM_WaveformOutputStop(&hhrtim1, HRTIM_OUTPUT_TB1|HRTIM_OUTPUT_TB2);
}

int main(void)
{
    System_Init();
		
	GPIO_Test_Init();
	
	QPR_Init(&QPR_Controller_U_Alpha, Kp, Kr, value_2pi * 50, 5.0f, 0.00005f);
	QPR_Init(&QPR_Controller_U_Beta,  Kp, Kr, value_2pi * 50, 5.0f, 0.00005f);
	
//	QPR_Init(&QPR_Controller_I0, 0.2, 2,  value_2pi * 50, 5.0f, 0.00005f);
	
	QPR_Init(&QPR_Controller_I_Alpha_50HZ , 0.2, 50, value_2pi * 50, 5.0f, 0.00005f);
	QPR_Init(&QPR_Controller_I_Beta_50HZ  , 0.2, 50, value_2pi * 50, 5.0f, 0.00005f);
	
	QPR_Init(&QPR_Controller_I_Alpha_150HZ, 0.2, kp_2,  value_2pi * 150, 5.0f, 0.00005f);
	QPR_Init(&QPR_Controller_I_Beta_150HZ , 0.2, kp_2,  value_2pi * 150, 5.0f, 0.00005f);
	
	QPR_Init(&QPR_Controller_I_Alpha_250HZ, 0.2, kp_2,  value_2pi * 250, 5.0f, 0.00005f);
	QPR_Init(&QPR_Controller_I_Beta_250HZ , 0.2, kp_2,  value_2pi * 250, 5.0f, 0.00005f);

    Inverter_Freq_Set(INV_FREQ_DEFAULT_HZ);
    Unipolar_ThreePhase_Out(0.0f, 0.0f, 1.0f);

	while (1)
    {	
		Key_val = KEY_Scan(1);	
		if(Key_val == KEY2_PRES)
		{
			Mode++;
			Mode %= 4;
		}

		switch(Mode)
		{
			case 0:    //逆变单极性倍频控制模式
				if(Key_val == KEY1_PRES)
                {
					DC_AC_CloseLoop = 1;
                    Inverter_Output_Start();
                }
				else if(Key_val == KEY5_PRES)
					DC_AC_CloseLoop = 0;
				else if(Key_val == KEY3_PRES)
				{
                    DC_AC_CloseLoop = 0;
                    Inverter_Output_Start();
				}
				else if(Key_val == KEY4_PRES)
				{
                    Inverter_Output_Stop();
				}
			break;	
				
			case 1:    //逆变输出调压模式
				if(Key_val == KEY1_PRES)
					Iset += 0.1f;
				else if(Key_val == KEY5_PRES)
					Iset -= 0.1f;
				else if(Key_val == KEY3_PRES)
					Uset += 0.5f;
				else if(Key_val == KEY4_PRES)
					Uset -= 0.5f;
			break;	
				
			case 2:    //整流输入能量回馈模式
				if(Key_val == KEY1_PRES)
					AC_DC_CloseLoop = 1;
				else if(Key_val == KEY5_PRES)
					AC_DC_CloseLoop = 0;
				if(Key_val == KEY3_PRES)
				{
					AC_DC_OpenLoop = 1;
					HAL_HRTIM_WaveformOutputStart(&hhrtim1,HRTIM_OUTPUT_TC1|HRTIM_OUTPUT_TC2);	
					HAL_HRTIM_WaveformOutputStart(&hhrtim1,HRTIM_OUTPUT_TD1|HRTIM_OUTPUT_TD2);
					HAL_HRTIM_WaveformOutputStart(&hhrtim1,HRTIM_OUTPUT_TF1|HRTIM_OUTPUT_TF2);	
				}
				else if(Key_val == KEY4_PRES)
				{
					AC_DC_OpenLoop = 0;
					HAL_HRTIM_WaveformOutputStop(&hhrtim1, HRTIM_OUTPUT_TC1|HRTIM_OUTPUT_TC2);
					HAL_HRTIM_WaveformOutputStop(&hhrtim1, HRTIM_OUTPUT_TD1|HRTIM_OUTPUT_TD2);
					HAL_HRTIM_WaveformOutputStop(&hhrtim1, HRTIM_OUTPUT_TF1|HRTIM_OUTPUT_TF2);	
				}
			break;

			case 3:    //逆变调频模式：20-100Hz，KEY3加频率，KEY4减频率
				if(Key_val == KEY1_PRES)
                {
                    DC_AC_CloseLoop = 0;
                    Inverter_Output_Start();
                }
				else if(Key_val == KEY5_PRES)
                {
                    Inverter_Output_Stop();
                }
				else if(Key_val == KEY3_PRES)
					Inverter_Freq_Step(INV_FREQ_STEP_HZ);
				else if(Key_val == KEY4_PRES)
					Inverter_Freq_Step(-INV_FREQ_STEP_HZ);
			break;
		}	
		LCD_Show();
	}
}
void LCD_Show(void)
{	
	LCD_printf(10, line1, BLACK, WHITE, 12, 0, "Mode: %d", Mode);	
	LCD_printf(10, line2, BLACK, WHITE, 12, 0, "DA_cl: %d, DA_op: %d", DC_AC_CloseLoop, DC_AC_OpenLoop);	
	LCD_printf(10, line3, BLACK, WHITE, 12, 0, "DA_cl: %d, DA_op: %d", AC_DC_CloseLoop, AC_DC_OpenLoop);	
	
	LCD_printf(10, line4, BLACK, WHITE, 12, 0, "U:%.1f I:%.1f F:%.0f", Uset, Iset, current_freq);	
	
	LCD_printf(10, line5, BLACK, WHITE, 12, 0, "Uab_rms: %.3f", Uab_rms);	
	LCD_printf(10, line6, BLACK, WHITE, 12, 0, "Ubc_rms: %.3f", Ubc_rms);	
	LCD_printf(10, line7, BLACK, WHITE, 12, 0, "I0_rms: %.3f", I0_rms);	
	LCD_printf(10, line8, BLACK, WHITE, 12, 0, "Ia_rms: %.3f", Ia_rms);	
	LCD_printf(10, line9, BLACK, WHITE, 12, 0, "Ib_rms: %.3f", Ib_rms);	
	LCD_printf(10, line10, BLACK, WHITE, 12, 0, "Ic_rms: %.3f", Ic_rms);	
}
/****************************初始化******************************/
void System_Init(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();	
	MX_CORDIC_Init();        /* 初始化CORDIC - 三角函数硬件加速器 */
	LCD_Init();
	LCD_Fill(0,0,LCD_W,LCD_H,WHITE);
	KEY_Init();
//	MX_USART1_UART_Init(115200);
	
//	MX_DAC1_Init();
//	HAL_DAC_Start(&hdac1, DAC_CHANNEL_2);

//	MX_DAC2_Init();
//	HAL_DAC_Start(&hdac2, DAC_CHANNEL_1);
	
	MX_HRTIM1_Init();
	
	MX_TIM3_Init(50 - 1);  
	MX_TIM6_Init(50 - 1);	
	
	MX_DMA_Init();
	MX_ADC1_Init();
	MX_ADC2_Init();
	MX_ADC3_Init();
	MX_ADC4_Init();
	MX_ADC5_Init();
	
	HAL_ADC_Start_DMA(&hadc1, ADC1_Data, ADC_BUFFER_SIZE);
	HAL_ADC_Start_DMA(&hadc2, ADC2_Data, ADC_BUFFER_SIZE);
	HAL_ADC_Start_DMA(&hadc3, ADC3_Data, ADC_BUFFER_SIZE);
	HAL_ADC_Start_DMA(&hadc4, ADC4_Data, ADC_BUFFER_SIZE);
	HAL_ADC_Start_DMA(&hadc5, ADC5_Data, ADC_BUFFER_SIZE);
		
	HAL_TIM_Base_Start(&htim6);		
	HAL_TIM_Base_Start_IT(&htim3); 	
}

/***************************中断服务*****************************/
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
	if (htim->Instance == TIM3) 
	{	  	
		HAL_GPIO_WritePin(GPIOD, GPIO_PIN_6, GPIO_PIN_SET);
		theta += Add_theta;
		if(theta >= value_2pi) theta -= value_2pi; 
		Add_theta = value_2pi / angle;
		
/************************* 单相全桥单极性倍频逆变控制 *************************/
		Ubc = (ADC1_Data[count] * Uref - 1.5f) * 39.4389f / 32.54f * 32.117f;
		Uab = (ADC2_Data[count] * Uref - 1.5f) * 42.1408f / 32.54f * 32.21f;
		
		Uab_rms = cac_rms_Ua(Uab);
		Ubc_rms = cac_rms_Ub(Ubc);
		
	    V_alpha = (Uab * 2 + Ubc) * 0.333333f;
		V_beta = Ubc * 0.5773502f;	
		
		cordic_sin_cos_fast(theta, &sin_theta, &cos_theta);
		
		float32_t V_alpha_target = Uset * SQRT2_SQRT3 * sin_theta;
		float32_t V_beta_target  = Uset * SQRT2_SQRT3 * cos_theta;
        float32_t inv_udc = (Udc > 1.0f) ? (1.0f / Udc) : 0.0f;
		
		if(DC_AC_CloseLoop == 1)
		{
			V_alpha_out = QPR_Update(&QPR_Controller_U_Alpha, V_alpha_target, V_alpha) * gain + V_alpha_target;
			V_beta_out  = QPR_Update(&QPR_Controller_U_Beta , V_beta_target , V_beta ) * gain + V_beta_target;
            Unipolar_ThreePhase_AlphaBeta_Out(V_alpha_out, V_beta_out, Udc);
		}
		else
		{
            Unipolar_ref = clampf(INV_LINE_RMS_TO_MOD * Uset * inv_udc, 0.0f, INV_UNIPOLAR_MOD_LIMIT);
            V_unipolar_out = 0.5f * Unipolar_ref * Udc;
            V_alpha_out = V_alpha_target;
            V_beta_out = V_beta_target;
            Unipolar_ThreePhase_Out(Unipolar_ref, sin_theta, cos_theta);
		}
		/************************* 三相整流控制 *************************/	
		Ia = (ADC4_Data[count] * Iref - 1.65f) * 4.9363f / 2.21f * 2.17f;                
		Ib = (ADC3_Data[count] * Iref - 1.65f) * 4.8767f / 1.992f * 1.9842f;
		Ic = (ADC5_Data[count] * Iref - 1.65f) * 4.9354f / 1.774f * 1.7506f;		
		
		Ia_rms = cac_rms_Ia(Ia);
		Ib_rms = cac_rms_Ib(Ib);
		Ic_rms = cac_rms_Ic(Ic);

		I0 = (Ia + Ib + Ic) * 0.333333f;                           //零序电流
		I0_rms = cac_rms_I0(I0);
				
		float32_t Ia_z = Ia - I0;                                   //零序解耦
		float32_t Ib_z = Ib - I0;
		
		clarke_transform(Ia_z, Ib_z, &I_alpha, &I_beta);
		float32_t I_alpha_target = Iset * SQRT2 * sin_theta;        //生成静止坐标系给定值
		float32_t I_beta_target  = Iset * SQRT2 * cos_theta;
	
		if(AC_DC_CloseLoop == 1)                                    //PR闭环
		{
			I_alpha_out = QPR_Update3(&QPR_Controller_I_Alpha_50HZ,
									  &QPR_Controller_I_Alpha_150HZ,
									  &QPR_Controller_I_Alpha_250HZ,
									  I_alpha_target, I_alpha) * gain_2 + V_alpha_target;
			
			I_beta_out  = QPR_Update3(&QPR_Controller_I_Beta_50HZ,
									  &QPR_Controller_I_Beta_150HZ,
									  &QPR_Controller_I_Beta_250HZ,
									  I_beta_target,  I_beta ) * gain_2 + V_beta_target;
			
			float32_t Z0_inv = svpwm_calc_z0(V_alpha_out, V_beta_out);
			float32_t Z0_rec_base = svpwm_calc_z0(I_alpha_out, I_beta_out);
			float32_t V0_ff = Z0_inv - Z0_rec_base;
//			float32_t V0_pr = QPR_Update(&QPR_Controller_I0, 0.0f, I0);
//			V0_pr = clampf(V0_pr, -ZERO_V_LIMIT, ZERO_V_LIMIT);
			V0_ctrl = clampf(V0_ff, -ZERO_V_LIMIT, ZERO_V_LIMIT);
			
			svpwm_output_alpha_beta(I_alpha_out, I_beta_out, V0_ctrl, Udc, &svpwm_rec_t, SVPWM_BRIDGE_RECTIFIER);
		}
		else if(AC_DC_CloseLoop == 0)                               //PR开环
		{	
			I_alpha_out = I_alpha_target + V_alpha_out;
			I_beta_out  = I_beta_target + V_beta_out;
			svpwm_output_alpha_beta(I_alpha_out, I_beta_out, V0_ctrl, Udc, &svpwm_rec_t, SVPWM_BRIDGE_RECTIFIER);
		}
		if(Ic_rms > 4)
		{
			HAL_HRTIM_WaveformOutputStop(&hhrtim1, HRTIM_OUTPUT_TC1|HRTIM_OUTPUT_TC2);
			HAL_HRTIM_WaveformOutputStop(&hhrtim1, HRTIM_OUTPUT_TD1|HRTIM_OUTPUT_TD2);
			HAL_HRTIM_WaveformOutputStop(&hhrtim1, HRTIM_OUTPUT_TF1|HRTIM_OUTPUT_TF2);	
		}
		
		if(++count >= ADC_BUFFER_SIZE) {count = 0;}        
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