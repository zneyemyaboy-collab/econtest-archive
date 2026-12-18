
#include "Matrix_pwm.h"
//�߼���ʱ��168M���ͼ���ʱ��84M
// ���ò�������
//����任����ʱ��ʹ��
#define PWM_FREQ 10000    // Ŀ��Ƶ��10kHz
#define CLOCK_FREQ 4200000 // 168M��Ƶ��/������ʱ��ARR��/���������ģʽ��Ƶ�ʣ�

// ����ARR��PSC��ʾ��ֵ��
uint32_t arr = (CLOCK_FREQ / PWM_FREQ) - 1;
uint16_t psc = 1 - 1;


/*���´����ǲ�ͬ��ʱ������ͬ������*/
void PWM_Out(uint16_t PWMx, float Duty, float Dead_Duty) 
{
    TIM_TypeDef* TIMx = NULL;
    uint32_t pulse, Dead_pulse;
		//��֤ͬ��ͬ��
		TIM_Cmd(TIM2,DISABLE);
    // ������Ч�Լ��
    if (Duty < 0.0f || Duty > 1.0f) return;
    if (Dead_Duty < 0.0f || Dead_Duty > 1.0f) return;

    switch (PWMx) 
			{
        // ��ͨ��PWM���
        case PWM1: 
            TIMx = TIM1;
						TIM_Cmd(TIMx, DISABLE);
						TIM_SetCounter(TIMx,0);
            pulse = Duty* (TIMx->ARR + 1);
            TIM_SetCompare1(TIMx, pulse);
						TIM_Cmd(TIMx, ENABLE);
            break;
        
        case PWM2:
            TIMx = TIM1;
						TIM_Cmd(TIMx, DISABLE);
            pulse = Duty  * (TIMx->ARR + 1) ;
            TIM_SetCompare2(TIMx, pulse);
						TIM_Cmd(TIMx, ENABLE);
            break;

        case PWM3:
            TIMx = TIM1;
						TIM_Cmd(TIMx, DISABLE);
						pulse = Duty  * (TIMx->ARR + 1) ;
            TIM_SetCompare3(TIMx, pulse);
						TIM_Cmd(TIMx, ENABLE);
            break;
				case PWM4:
            TIMx = TIM8;
						TIM_Cmd(TIMx, DISABLE);
            pulse = Duty  * (TIMx->ARR + 1) ;
            TIM_SetCompare3(TIMx, pulse);
						TIM_Cmd(TIMx, ENABLE);
            break;
			  case PWM5:
            TIMx = TIM8;
						TIM_Cmd(TIMx, DISABLE);
            pulse = Duty  * (TIMx->ARR + 1) ;
            TIM_SetCompare2(TIMx, pulse);
						TIM_Cmd(TIMx, ENABLE);
            break;
	      case PWM6:
            TIMx = TIM8;
						TIM_Cmd(TIMx, DISABLE);
            pulse = Duty  * (TIMx->ARR + 1) ;
            TIM_SetCompare1(TIMx, pulse);
						TIM_Cmd(TIMx, ENABLE);
            break;

        // ͨ�û���
        case PWM7: 
            TIMx = TIM4;
            TIM_Cmd(TIMx, DISABLE);
						TIM_SetCounter(TIMx,0);
						pulse = Duty  * (TIMx->ARR + 1) ;
            Dead_pulse = Dead_Duty  * (TIMx->ARR + 1) ;
            TIM_SetCompare1(TIMx, pulse - Dead_pulse);
            TIM_SetCompare2(TIMx, pulse + Dead_pulse);	//ע����CH2�ĵͼ��Եģ����Ե͵�ƽ�Ŀ�խ����ռ�ձ�
						TIM_Cmd(TIMx, ENABLE);
            break;

				case PWM8: 
            TIMx = TIM4;
            TIM_Cmd(TIMx, DISABLE);
						pulse = Duty  * (TIMx->ARR + 1) ;
            Dead_pulse = Dead_Duty  * (TIMx->ARR + 1) ;
            TIM_SetCompare3(TIMx, pulse - Dead_pulse);
            TIM_SetCompare4(TIMx, pulse + Dead_pulse);
						TIM_Cmd(TIMx, ENABLE);
            break;
        case PWM9: 
            TIMx = TIM3;
            TIM_Cmd(TIMx, DISABLE);
						pulse = Duty  * (TIMx->ARR + 1) ;
            Dead_pulse = Dead_Duty  * (TIMx->ARR + 1) ;
            TIM_SetCompare1(TIMx, pulse - Dead_pulse);
            TIM_SetCompare2(TIMx, pulse + Dead_pulse);
						TIM_Cmd(TIMx, ENABLE);
            break;
//        case PWM10: 
//            TIMx = TIM2;
//            TIM_Cmd(TIMx, DISABLE);
//						pulse = Duty  * (TIMx->ARR + 1) ;
//            Dead_pulse = Dead_Duty  * (TIMx->ARR + 1) ;
//            TIM_SetCompare1(TIMx, pulse - Dead_pulse);
//            TIM_SetCompare2(TIMx, pulse + Dead_pulse);
//						TIM_Cmd(TIMx, ENABLE);
            break;
        case PWM11: 
            TIMx = TIM5;
            TIM_Cmd(TIMx, DISABLE);
						pulse = Duty  * (TIMx->ARR + 1) ;
            Dead_pulse = Dead_Duty  * (TIMx->ARR + 1) ;
            TIM_SetCompare1(TIMx, pulse - Dead_pulse);
            TIM_SetCompare2(TIMx, pulse + Dead_pulse);
						TIM_Cmd(TIMx, ENABLE);
            break;
        case PWM12: 
            TIMx = TIM5;
            TIM_Cmd(TIMx, DISABLE);
						pulse = Duty  * (TIMx->ARR + 1) ;
            Dead_pulse = Dead_Duty  * (TIMx->ARR + 1) ;
            TIM_SetCompare3(TIMx, pulse - Dead_pulse);
            TIM_SetCompare4(TIMx, pulse + Dead_pulse);
						TIM_Cmd(TIMx, ENABLE);
            break;
				
				
        default:
            return;
    }
	//TIM_Cmd(TIM2,ENABLE);
}

                
/*��ʱ��2������ʱ��1��8*/
//��Ƶ��168 000 000
void TIM2_Master_Config(void) 
{
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStruct;
    TIM_OCInitTypeDef TIM_OCInitStruct;

    // ʱ��ʹ��
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);

    // ʱ������
    TIM_TimeBaseStruct.TIM_Prescaler = 1-1;
    TIM_TimeBaseStruct.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseStruct.TIM_Period = 10-1;
    TIM_TimeBaseStruct.TIM_ClockDivision = TIM_CKD_DIV1;
		TIM_TimeBaseStruct.TIM_RepetitionCounter=0;
    TIM_TimeBaseInit(TIM2, &TIM_TimeBaseStruct);

	
	
    // ��ģʽ���ã������¼�����TRGO
    TIM_SelectOutputTrigger(TIM2, TIM_TRGOSource_Update);
    TIM_SelectMasterSlaveMode(TIM2, TIM_MasterSlaveMode_Enable);

    // ������ʱ��
    TIM_Cmd(TIM2, DISABLE);
}


void TIM1_Slave_Config(void) 
{
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStruct;
		TIM_OCInitTypeDef	TIM_OCInitStruct;
		GPIO_InitTypeDef GPIO_InitStruct;    
		TIM_BDTRInitTypeDef TIM_BDTRInitStruct; 
    //ʱ��ʹ��
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM1, ENABLE);
		RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOE, ENABLE);
  
		GPIO_InitStruct.GPIO_Pin = GPIO_Pin_8 | GPIO_Pin_9 | GPIO_Pin_10 | 
                              GPIO_Pin_11 | GPIO_Pin_12 | GPIO_Pin_13;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_100MHz;
    GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_UP;
    GPIO_Init(GPIOE, &GPIO_InitStruct);   
	
		 // ���ø��ù���ӳ��
    GPIO_PinAFConfig(GPIOE, GPIO_PinSource8, GPIO_AF_TIM1);  // CH1N
    GPIO_PinAFConfig(GPIOE, GPIO_PinSource9, GPIO_AF_TIM1);  // CH1
    GPIO_PinAFConfig(GPIOE, GPIO_PinSource10, GPIO_AF_TIM1); // CH2N
    GPIO_PinAFConfig(GPIOE, GPIO_PinSource11, GPIO_AF_TIM1); // CH2
    GPIO_PinAFConfig(GPIOE, GPIO_PinSource12, GPIO_AF_TIM1); // CH3N
    GPIO_PinAFConfig(GPIOE, GPIO_PinSource13, GPIO_AF_TIM1); // CH3                       
	
    // ʱ�����ã�������ʱ��ͬ����
    TIM_TimeBaseStruct.TIM_Prescaler = psc;
    TIM_TimeBaseStruct.TIM_Period = arr;
		TIM_TimeBaseStruct.TIM_ClockDivision=TIM_CKD_DIV1;
    TIM_TimeBaseStruct.TIM_CounterMode = TIM_CounterMode_CenterAligned3;
    TIM_TimeBaseStruct.TIM_RepetitionCounter = 0;
    TIM_TimeBaseInit(TIM1, &TIM_TimeBaseStruct);

    // ��ģʽ���ã�ITR1����
    TIM_SelectInputTrigger(TIM1, TIM_TS_ITR1); // ����TIM2��TRGO
    TIM_SelectSlaveMode(TIM1, TIM_SlaveMode_External1);
    TIM_SelectMasterSlaveMode(TIM1, TIM_MasterSlaveMode_Enable);

	    // 4. ����Ƚ����ã���ͨ��PWM1ģʽ��
    TIM_OCInitStruct.TIM_OCMode = TIM_OCMode_PWM1;
    TIM_OCInitStruct.TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCInitStruct.TIM_OutputNState = TIM_OutputNState_Enable;
    TIM_OCInitStruct.TIM_OCPolarity = TIM_OCPolarity_High;
    TIM_OCInitStruct.TIM_OCNPolarity = TIM_OCNPolarity_High;
    TIM_OCInitStruct.TIM_OCIdleState = TIM_OCIdleState_Set;
    TIM_OCInitStruct.TIM_OCNIdleState = TIM_OCNIdleState_Reset;
		

		
    // ͨ��1����
    TIM_OCInitStruct.TIM_Pulse = 0; // Ĭ��50%ռ�ձ�
    TIM_OC1Init(TIM1, &TIM_OCInitStruct);
    TIM_OC1PreloadConfig(TIM1, TIM_OCPreload_Enable);

    // ͨ��2����
    TIM_OCInitStruct.TIM_Pulse = 0; // Ĭ��40%ռ�ձ�
    TIM_OC2Init(TIM1, &TIM_OCInitStruct);
    TIM_OC2PreloadConfig(TIM1, TIM_OCPreload_Enable);

    // ͨ��3����
    TIM_OCInitStruct.TIM_Pulse = 0; // Ĭ��0%ռ�ձ�
    TIM_OC3Init(TIM1, &TIM_OCInitStruct);
    TIM_OC3PreloadConfig(TIM1, TIM_OCPreload_Enable);

    // 5. ����ʱ�����ã���λ��ns��
    TIM_BDTRInitStruct.TIM_OSSRState = TIM_OSSRState_Enable;
    TIM_BDTRInitStruct.TIM_OSSIState = TIM_OSSIState_Enable;
    TIM_BDTRInitStruct.TIM_LOCKLevel = TIM_LOCKLevel_1;
    TIM_BDTRInitStruct.TIM_DeadTime = 25;  // Լ152ns @168MHz
    TIM_BDTRInitStruct.TIM_Break = TIM_Break_Disable;
    TIM_BDTRConfig(TIM1, &TIM_BDTRInitStruct);


    // ������ʱ��
    TIM_ARRPreloadConfig(TIM1, ENABLE);
    TIM_CtrlPWMOutputs(TIM1, ENABLE);
    TIM_Cmd(TIM1, DISABLE);
}

void TIM8_Slave_Config(void) 
{
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStruct;
		GPIO_InitTypeDef GPIO_InitStructure;TIM_OCInitTypeDef  
		TIM_OCInitStructure;TIM_BDTRInitTypeDef TIM_BDTRInitStructure;
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM8, ENABLE);

		RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM8,ENABLE);  	//TIM1ʱ��ʹ��	
		RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE); //ʹ��PORTBʱ��	
		RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC, ENABLE); //ʹ��PORTCʱ��	
		RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE); //ʹ��PORTAʱ��	

    

		
	//CH3����Ƚ�ͨ�� GPIO ��ʼ��
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_8;           //GPIOC8
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;        //���ù���
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;	//�ٶ�100MHz
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;      //���츴�����
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;        //����
	GPIO_Init(GPIOC,&GPIO_InitStructure);              	//��ʼ��PC
	
	//CH3N����Ƚ�ͨ������ͨ�� GPIO ��ʼ��
  GPIO_InitStructure.GPIO_Pin =  GPIO_Pin_1;
  GPIO_Init(GPIOB, &GPIO_InitStructure);	
	//CH2����Ƚ�ͨ�� GPIO ��ʼ��
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_7;           //GPIOC7
	GPIO_Init(GPIOC,&GPIO_InitStructure);              	//��ʼ��PC	
	//CH2N����Ƚ�ͨ������ͨ�� GPIO ��ʼ��
  GPIO_InitStructure.GPIO_Pin =  GPIO_Pin_0;
  GPIO_Init(GPIOB, &GPIO_InitStructure);	
	// CH1����Ƚ�ͨ�� GPIO ��ʼ��
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6;           //GPIOC6
	GPIO_Init(GPIOC,&GPIO_InitStructure);              	//��ʼ��PC
	//CH1N����Ƚ�ͨ������ͨ�� GPIO ��ʼ��
  GPIO_InitStructure.GPIO_Pin =  GPIO_Pin_7;
  GPIO_Init(GPIOA, &GPIO_InitStructure);
	

	GPIO_PinAFConfig(GPIOC,GPIO_PinSource8,GPIO_AF_TIM8); //GPIOC8����Ϊ��ʱ��8 CH3
	GPIO_PinAFConfig(GPIOA,GPIO_PinSource1,GPIO_AF_TIM8); //GPIOA1����Ϊ��ʱ��8 CH3N
	GPIO_PinAFConfig(GPIOC,GPIO_PinSource7,GPIO_AF_TIM8); //GPIOC7����Ϊ��ʱ��8 CH2
	GPIO_PinAFConfig(GPIOA,GPIO_PinSource0,GPIO_AF_TIM8); //GPIOA0����Ϊ��ʱ��8 CH2N
	GPIO_PinAFConfig(GPIOC,GPIO_PinSource6,GPIO_AF_TIM8); //GPIOC6����Ϊ��ʱ��8 CH1
	GPIO_PinAFConfig(GPIOA,GPIO_PinSource7,GPIO_AF_TIM8); //GPIOA7����Ϊ��ʱ��8 CH1N
	
	
	// ʱ�����ã�������ʱ��ͬ����
    TIM_TimeBaseStruct.TIM_Prescaler = psc;
    TIM_TimeBaseStruct.TIM_Period = arr;
    TIM_TimeBaseStruct.TIM_CounterMode = TIM_CounterMode_CenterAligned3;
    TIM_TimeBaseStruct.TIM_RepetitionCounter = 0;
		TIM_TimeBaseStruct.TIM_ClockDivision=TIM_CKD_DIV1;
    TIM_TimeBaseInit(TIM8, &TIM_TimeBaseStruct);

    // ��ģʽ���ã�ITR1����
    TIM_SelectInputTrigger(TIM8, TIM_TS_ITR1); // ����TIM2��TRG1
    TIM_SelectSlaveMode(TIM8, TIM_SlaveMode_External1);
    TIM_SelectMasterSlaveMode(TIM8, TIM_MasterSlaveMode_Enable);
	
	//��ʼ��TIM8 Channel ����PWMģʽ
	TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1; //ѡ��ʱ��ģʽ:TIM������ȵ���ģʽ2
 	TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;//�Ƚ����ʹ��
	TIM_OCInitStructure.TIM_OutputNState = TIM_OutputNState_Enable;// �������ʹ��
	TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High;//�������:TIM����Ƚϼ��Ե�
	TIM_OCInitStructure.TIM_OCNPolarity = TIM_OCNPolarity_High;// �������ͨ����ƽ��������
	TIM_OCInitStructure.TIM_OCIdleState = TIM_OCIdleState_Set;// ���ͨ�����е�ƽ��������
	TIM_OCInitStructure.TIM_OCNIdleState = TIM_OCNIdleState_Reset;// �������ͨ�����е�ƽ��������
	
	
	TIM_OCInitStructure.TIM_Pulse = 0;  
	TIM_OC1Init(TIM8, &TIM_OCInitStructure);  //����Tָ���Ĳ�����ʼ������TIM8 OC1
	TIM_OC1PreloadConfig(TIM8, TIM_OCPreload_Enable);  //ʹ��TIM8��CCR1�ϵ�Ԥװ�ؼĴ���
	
	TIM_OCInitStructure.TIM_Pulse = 0;
	TIM_OC2Init(TIM8, &TIM_OCInitStructure);  //����Tָ���Ĳ�����ʼ������TIM8 OC2
	TIM_OC2PreloadConfig(TIM8, TIM_OCPreload_Enable);  //ʹ��TIM8��CCR1�ϵ�Ԥװ�ؼĴ���
	
	TIM_OCInitStructure.TIM_Pulse = 0;
	TIM_OC3Init(TIM8, &TIM_OCInitStructure);  //����Tָ���Ĳ�����ʼ������TIM8 OC3
	TIM_OC3PreloadConfig(TIM8, TIM_OCPreload_Enable);  //ʹ��TIM8��CCR1�ϵ�Ԥװ�ؼĴ���
	
	
  TIM_BDTRInitStructure.TIM_OSSRState = TIM_OSSRState_Enable;//TIM_OSSRState_Disable;
  TIM_BDTRInitStructure.TIM_OSSIState = TIM_OSSIState_Enable;//TIM_OSSRState_Disable;
  TIM_BDTRInitStructure.TIM_LOCKLevel = TIM_LOCKLevel_1;
  TIM_BDTRInitStructure.TIM_DeadTime = 25;
  TIM_BDTRInitStructure.TIM_Break = TIM_Break_Disable;
  TIM_BDTRConfig(TIM8, &TIM_BDTRInitStructure);
	




		
		TIM_ARRPreloadConfig(TIM8,ENABLE);//ARPEʹ��
	// �����ʹ�ܣ���ʹ�õ���ͨ�ö�ʱ��ʱ����䲻��Ҫ
		TIM_CtrlPWMOutputs(TIM8, ENABLE);

		TIM_Cmd(TIM8, DISABLE);

}


void TIM4_Slave_Config(void) 
{
    GPIO_InitTypeDef GPIO_InitStruct;
    TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStruct;
    TIM_OCInitTypeDef TIM_OCInitStruct;

    // 1. ����ʱ��
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM4, ENABLE);
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOD, ENABLE);

    // 2. ����GPIO��TIM4ͨ��1-4��ӦPD12-PD15��
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_12 | GPIO_Pin_13 | GPIO_Pin_14 | GPIO_Pin_15;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_100MHz;
    GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_UP;
    GPIO_Init(GPIOD, &GPIO_InitStruct);

    // ���ø��ù��ܣ�TIM4��
    GPIO_PinAFConfig(GPIOD, GPIO_PinSource12, GPIO_AF_TIM4);
    GPIO_PinAFConfig(GPIOD, GPIO_PinSource13, GPIO_AF_TIM4);
    GPIO_PinAFConfig(GPIOD, GPIO_PinSource14, GPIO_AF_TIM4);
    GPIO_PinAFConfig(GPIOD, GPIO_PinSource15, GPIO_AF_TIM4);

    // 3. ���ö�ʱ��ʱ�������Ķ���ģʽ��
    TIM_TimeBaseInitStruct.TIM_Prescaler = psc;
    TIM_TimeBaseInitStruct.TIM_CounterMode = TIM_CounterMode_CenterAligned3; // ���Ķ���ģʽ1
    TIM_TimeBaseInitStruct.TIM_Period = arr;
    TIM_TimeBaseInitStruct.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseInit(TIM4, &TIM_TimeBaseInitStruct);

		// ��ģʽ���ã�ITR1����
    TIM_SelectInputTrigger(TIM4, TIM_TS_ITR1); // ����TIM4��TRG1
    TIM_SelectSlaveMode(TIM4, TIM_SlaveMode_External1);
    TIM_SelectMasterSlaveMode(TIM4, TIM_MasterSlaveMode_Enable);

    // 4. ����ͨ��1��PWM1ģʽ��ռ�ձ�50%��
    TIM_OCInitStruct.TIM_OCMode = TIM_OCMode_PWM1;
    TIM_OCInitStruct.TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCInitStruct.TIM_Pulse = 0;  // 50%ռ�ձ�
    TIM_OCInitStruct.TIM_OCPolarity = TIM_OCPolarity_High;
    TIM_OC1Init(TIM4, &TIM_OCInitStruct);
    TIM_OC1PreloadConfig(TIM4, TIM_OCPreload_Enable);

    // 5. ����ͨ��2//��ֹû�������ջ�mos

    TIM_OCInitStruct.TIM_Pulse = 0;  
		TIM_OCInitStruct.TIM_OCPolarity = TIM_OCPolarity_Low;
    TIM_OC2Init(TIM4, &TIM_OCInitStruct);
    TIM_OC2PreloadConfig(TIM4, TIM_OCPreload_Enable);

    // 6. ����ͨ��3������ͨ��1���������Է�ת��

    TIM_OCInitStruct.TIM_Pulse = 0;
		TIM_OCInitStruct.TIM_OCPolarity = TIM_OCPolarity_High;
    TIM_OC3Init(TIM4, &TIM_OCInitStruct);
    TIM_OC3PreloadConfig(TIM4, TIM_OCPreload_Enable);

    // 7. ����ͨ��4������ͨ��2���������Է�ת��

    TIM_OCInitStruct.TIM_Pulse = 0;
		TIM_OCInitStruct.TIM_OCPolarity = TIM_OCPolarity_Low;
		TIM_OC4Init(TIM4, &TIM_OCInitStruct);
    TIM_OC4PreloadConfig(TIM4, TIM_OCPreload_Enable);

    // 8. ʹ��ARRԤװ�غ�������ʱ��
    TIM_ARRPreloadConfig(TIM4, ENABLE);
    TIM_Cmd(TIM4, DISABLE);

}

void TIM5_Slave_Config(void) 
{
	GPIO_InitTypeDef GPIO_InitStruct;
    TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStruct;
    TIM_OCInitTypeDef TIM_OCInitStruct;

    // 1. ����ʱ��
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM5, ENABLE);
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);

    // 2. ����GPIO��PA0~PA3����ΪTIM5_CH1~CH4��
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1 | GPIO_Pin_2 | GPIO_Pin_3;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_100MHz;
    GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_UP;
    GPIO_Init(GPIOA, &GPIO_InitStruct);

	  // ���ø��ù��ܣ�TIM5��
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource0, GPIO_AF_TIM5); // PA0 -> TIM5_CH1
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource1, GPIO_AF_TIM5); // PA1 -> TIM5_CH2
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource2, GPIO_AF_TIM5); // PA2 -> TIM5_CH3
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource3, GPIO_AF_TIM5); // PA3 -> TIM5_CH4
		
    // 3. ���ö�ʱ��ʱ��
    TIM_TimeBaseInitStruct.TIM_Prescaler = psc;
    TIM_TimeBaseInitStruct.TIM_CounterMode = TIM_CounterMode_CenterAligned3; 
    TIM_TimeBaseInitStruct.TIM_Period = arr;
    TIM_TimeBaseInitStruct.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseInit(TIM5, &TIM_TimeBaseInitStruct);

		// ��ģʽ���ã�ITR0����
    TIM_SelectInputTrigger(TIM5, TIM_TS_ITR0); // ����TIM4��TRG1
    TIM_SelectSlaveMode(TIM5, TIM_SlaveMode_External1);
    TIM_SelectMasterSlaveMode(TIM5, TIM_MasterSlaveMode_Enable);

    // 4. ����ͨ��1~4ΪPWMģʽ
    TIM_OCInitStruct.TIM_OCMode = TIM_OCMode_PWM1;
    TIM_OCInitStruct.TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCInitStruct.TIM_OCPolarity = TIM_OCPolarity_High;

    // ͨ��1��PA0��
    TIM_OCInitStruct.TIM_Pulse = 0; // ��ʼռ�ձ�Ϊ0
    TIM_OC1Init(TIM5, &TIM_OCInitStruct);
    TIM_OC1PreloadConfig(TIM5, TIM_OCPreload_Enable);

    // ͨ��2��PA1��
    TIM_OCInitStruct.TIM_Pulse = 0;
		TIM_OCInitStruct.TIM_OCPolarity = TIM_OCPolarity_Low;
    TIM_OC2Init(TIM5, &TIM_OCInitStruct);
    TIM_OC2PreloadConfig(TIM5, TIM_OCPreload_Enable);

    // ͨ��3��PA2��
    TIM_OCInitStruct.TIM_Pulse = 0;
		TIM_OCInitStruct.TIM_OCPolarity = TIM_OCPolarity_High;
    TIM_OC3Init(TIM5, &TIM_OCInitStruct);
    TIM_OC3PreloadConfig(TIM5, TIM_OCPreload_Enable);

    // ͨ��4��PA3��
    TIM_OCInitStruct.TIM_Pulse = 0;
		TIM_OCInitStruct.TIM_OCPolarity = TIM_OCPolarity_Low;
    TIM_OC4Init(TIM5, &TIM_OCInitStruct);
    TIM_OC4PreloadConfig(TIM5, TIM_OCPreload_Enable);

    // 5. ʹ��ARRԤװ�غ�������ʱ��
    TIM_ARRPreloadConfig(TIM5, ENABLE);
    TIM_Cmd(TIM5, DISABLE);
}
void TIM3_Slave_Config(void) 
{
		GPIO_InitTypeDef GPIO_InitStruct;
    TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStruct;
    TIM_OCInitTypeDef TIM_OCInitStruct;

    // 1. ����ʱ��
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);  // ��ΪTIM3
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE); // ��ΪGPIOB

    // 2. ����GPIO��TIM3ͨ��1-2��ӦPB4-PB5��
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_4 | GPIO_Pin_5;   // PB4 & PB5
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_100MHz;
    GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_UP;
    GPIO_Init(GPIOB, &GPIO_InitStruct);

    // ���ø��ù��ܣ�TIM3��
    GPIO_PinAFConfig(GPIOB, GPIO_PinSource4, GPIO_AF_TIM3);  // PB4 -> TIM3_CH1
    GPIO_PinAFConfig(GPIOB, GPIO_PinSource5, GPIO_AF_TIM3);  // PB5 -> TIM3_CH2

    // 3. ���ö�ʱ��ʱ�������Ķ���ģʽ��
    TIM_TimeBaseInitStruct.TIM_Prescaler = psc;
    TIM_TimeBaseInitStruct.TIM_CounterMode = TIM_CounterMode_CenterAligned3;
    TIM_TimeBaseInitStruct.TIM_Period = arr;
    TIM_TimeBaseInitStruct.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseInit(TIM3, &TIM_TimeBaseInitStruct);  // ��ΪTIM3

		// ��ģʽ���ã�ITR1����
    TIM_SelectInputTrigger(TIM3, TIM_TS_ITR1); // ����TIM4��TRG1
    TIM_SelectSlaveMode(TIM3, TIM_SlaveMode_External1);
    TIM_SelectMasterSlaveMode(TIM3, TIM_MasterSlaveMode_Enable);

    // 4. ����ͨ��1��PWM1ģʽ��ռ�ձ�50%��
    TIM_OCInitStruct.TIM_OCMode = TIM_OCMode_PWM1;
    TIM_OCInitStruct.TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCInitStruct.TIM_Pulse = 0;
    TIM_OCInitStruct.TIM_OCPolarity = TIM_OCPolarity_High;
    TIM_OC1Init(TIM3, &TIM_OCInitStruct);  // ͨ��1
    TIM_OC1PreloadConfig(TIM3, TIM_OCPreload_Enable);

    // 5. ����ͨ��2
    TIM_OCInitStruct.TIM_OCMode = TIM_OCMode_PWM1;  // ����PWM2ģʽ
    TIM_OCInitStruct.TIM_Pulse = 0;
    TIM_OCInitStruct.TIM_OCPolarity = TIM_OCPolarity_Low;
    TIM_OC2Init(TIM3, &TIM_OCInitStruct);  // ͨ��2
    TIM_OC2PreloadConfig(TIM3, TIM_OCPreload_Enable);

    // 6. ʹ��ARRԤװ�غ�������ʱ��
    TIM_ARRPreloadConfig(TIM3, ENABLE);
    TIM_Cmd(TIM3, DISABLE);
}

void Master_Cmd(FunctionalState Newstate)
{
	if(Newstate==ENABLE)
	{
		TIM_Cmd(TIM2,ENABLE);
	}
	else
	{
		TIM_Cmd(TIM2,DISABLE);
	}
}