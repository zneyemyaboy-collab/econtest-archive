#include "main.h"

/***************************函数声明*****************************/
void System_Init(void);
void SystemClock_Config(void);
void LCD_Show(void);

/***************************变量定义*****************************/
SVPWM_T         svpwm_t;                     //SVPWM调制

PID_TypeDef     Force_Loop;			         //力矩环(增量式)
PID_CONTROLLER  Position_Loop;			     //位置环(位置式)
PID_CONTROLLER  Position_Loop2;			     //位置环(位置式)

PID_CONTROLLER  Speed_Loop;			         //速度环（位置式）
PID_CONTROLLER  Speed_Loop2;			     //速度环（位置式）

PID_CONTROLLER  PI_d;			             //速度环（位置式）
PID_CONTROLLER  PI_q;			             //速度环（位置式）

float32_t Ia, Ib, Ic;
float32_t Va, Vb, Vc;
float32_t Udc=12.0f; 
float32_t Id_target=0.0f, Iq_target=5.0f;                 

uint16_t  EncoderNum=0, KeyNum=0, Mode=0;    //外部控制参数

float32_t zero_electric_angle=0, zero_electric_angle2=0;    //电机零电角度
extern int pole_pairs;                       //电机极对数    

float32_t target_angle=3;                    //目标电机角度 
float32_t angle=0, angle2=0;                 //电机角度

float32_t target_speed=0;					 //目标电机速度
float32_t speed=0, speed2=0;				 //电机速度

extern uint16_t adc1_value, adc1_offset;
extern uint16_t adc2_value, adc2_offset;

uint8_t tune_started = 0;
/***************************主函数区*****************************/
void Zero_electric_angle_calibration(SVPWM_T *svpwm_t,int pole_pair)
{
//	printf("========零位校准开始========\n");
	svpwm(0,3,_electricalAngle(1.5*PI,pole_pairs),12,svpwm_t);
	svpwm(0,3,_electricalAngle(1.5*PI,pole_pairs),12,svpwm_t);
	HAL_Delay(2000);
	
	float read_angle = AS5600_GetAngle();
	float read_angle2 = AS5600_GetAngle2();
//	printf("当前主电机机械角度为：%.2f\n主电机电角度为：%.2f\n",read_angle,_electricalAngle(1.5*PI,pole_pairs));
//	printf("当前从电机机械角度为：%.2f\n从电机电角度为：%.2f\n",read_angle2,_electricalAngle(1.5*PI,pole_pairs));
	
	zero_electric_angle=_electricalAngle(read_angle,pole_pairs);
	zero_electric_angle2=_electricalAngle(read_angle2,pole_pairs);
//	printf("主电机零电角度为：%.2f\n",zero_electric_angle);
//	printf("从电机零电角度为：%.2f\n",zero_electric_angle2);
//	printf("====初试化完毕 开启中断====\n");
}

int main(void)
{
    System_Init();
	
	Position_pid_init(&Position_Loop);
	Position_pid_init2(&Position_Loop2);
	
	Speed_pid_init(&Speed_Loop);
	Speed_pid_init2(&Speed_Loop2);
	
	PI_q_init(&PI_q);
	PI_d_init(&PI_d);

	GPIO_Test_Init();
	
	while (1)
    {	
		LCD_Show();				
		if(KEY_Scan(0)==1)
		{
			KeyNum++;
			KeyNum%=3;
		}
	}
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
	
	MX_USART1_UART_Init(115200);
	
	MX_DAC1_Init();
	
//	MX_TIM1_Init(8500 - 1);
	MX_HRTIM1_Init();
	
	MX_TIM2_Init(50 - 1);
	MX_TIM3_Init(5000 - 1);   
	
	MX_ADC1_Init();
	HAL_ADC_Start(&hadc1);
	MX_ADC2_Init();
	HAL_ADC_Start(&hadc2);
	
	ADC_calibrate_current_offset();//adc校准
	
	Encoder_TIM5_Init();
	
	MX_I2C1_Init();	
	MX_I2C2_Init();
	AS5600_Speed_Init_I2C();
	AS5600_Speed_Init_I2C2();
	
	Zero_electric_angle_calibration(&svpwm_t,pole_pairs);
	
//	HAL_TIM_Base_Start_IT(&htim3); 	
//	HAL_TIM_Base_Start_IT(&htim2); 	
}

void LCD_Show(void)
{
	LCD_printf(10,line1,BLACK,WHITE,12,0,"KeyNum:%d    ",KeyNum);
	LCD_printf(10,line2,BLACK,WHITE,12,0,"tar_speed:%f    ",target_speed);
	LCD_printf(10,line3,BLACK,WHITE,12,0,"angle1:%.2f    ",angle);
	LCD_printf(10,line4,BLACK,WHITE,12,0,"speed1:%.2f    ",speed);
//	LCD_printf(10,line5,BLACK,WHITE,12,0,"angle2:%.2f    ",angle2);
//	LCD_printf(10,line6,BLACK,WHITE,12,0,"speed2:%.2f    ",speed2);
	LCD_printf(10,line5,BLACK,WHITE,12,0,"Id_t:%.2f Id_C:%.2f ",Id_target,PI_d.Id_Current);
	LCD_printf(10,line6,BLACK,WHITE,12,0,"Iq_t:%.2f Iq_C:%.2f ",Iq_target,PI_q.Iq_Current);

	LCD_printf(10,line7,BLACK,WHITE,12,0,"ADC1:  %d    ",adc1_value);
	LCD_printf(10,line8,BLACK,WHITE,12,0,"I1:  %f    ",Ia);
	LCD_printf(10,line8+15,BLACK,WHITE,12,0,"I2:  %f    ",Ib);
	LCD_printf(10,line8+30,BLACK,WHITE,12,0,"I3:  %f    ",Ic);

//	LCD_printf(10,line5,BLACK,WHITE,12,0,"tar_speed:%.2f    ",target_speed);
//	LCD_printf(10,line6,BLACK,WHITE,12,0,"speed:%.2f    ",speed);
//	LCD_printf(10,line7,BLACK,WHITE,12,0,"tar_angle:%.2f    ",target_angle);
//	LCD_printf(10,line5,BLACK,WHITE,12,0,"Zero_angle:%.2f    ",zero_electric_angle);
//	LCD_printf(10,line6,BLACK,WHITE,12,0,"Uq:%.2f    ",Uq);
	
//	LCD_printf(10,line1,BLACK,WHITE,12,0,"Speed Mode       ");
//	LCD_printf(10,line2,BLACK,WHITE,12,0,"Position Mode       ");
//	LCD_printf(10,line3,BLACK,WHITE,12,0,"Current Mode       ");
//	
//	LCD_printf(100,KeyNum*16,BLACK,WHITE,12,0,"<<");
}
/***************************中断服务*****************************/
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
	if (htim->Instance == TIM3) 
	{	  		
		//双电机角度获取
		angle = AS5600_GetAngle();
		
		//双电机速度获取
		speed = -AS5600_GetSpeed();
					
		if(KeyNum == 0)
		{
			target_speed = Encoder_GetPosition();
		}
		if(KeyNum == 1)
		{
			target_angle = Encoder_GetPosition_2()*0.01;
			target_speed=pid_controller(&Position_Loop,0,AS5600_angle_difference(target_angle,angle));		
			
			speed=pid_controller(&Position_Loop2,0,AS5600_angle_difference(target_angle,angle2));
		}
		
		// 速度环计算，输出Iq目标值
//        Iq_target = pid_controller(&Speed_Loop, target_speed, speed);   
        
        // 电流限幅
        if(Iq_target > 1.0f){Iq_target = 1.0f;} 
        else if(Iq_target < -1.0f){Iq_target = -1.0f;}
		
		printf("%f,%f,%f,%f\n",Iq_target,PI_q.Iq_filtered,Id_target,PI_d.Id_filtered);
//		printf("%f,%f,%f,%f\n",PI_q.Iq_Current,PI_q.Iq_filtered,PI_d.Id_Current,PI_d.Id_filtered);
//		printf("%f,%f\n",Ia,Ib);
//		printf("%f\n",speed);
//		printf("%d,%d\n",adc1_offset,adc2_offset);
		
		HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_2);		

	}
	else if (htim->Instance == TIM2) 
	{
		adc1_value = HAL_ADC_GetValue(&hadc1);
		adc2_value = HAL_ADC_GetValue(&hadc2);

		Ia = (adc1_value - adc1_offset) * 0.026437441551f;
		Ib = (adc2_value - adc2_offset) * 0.026437441551f;
		
		svpwm_current(Id_target, Iq_target, Ia, Ib, _electricalAngle(angle, pole_pairs), Udc, &svpwm_t, &PI_d, &PI_q);
		
		HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_0);  		
		}
}

/***************************中断回调*****************************/
void TIM3_IRQHandler(void)
{
  HAL_TIM_IRQHandler(&htim3);
}

void TIM2_IRQHandler(void)
{
  HAL_TIM_IRQHandler(&htim2);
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


