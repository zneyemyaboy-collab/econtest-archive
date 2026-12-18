/**
  ******************************************************************************
    @file    Project/STM32F4xx_StdPeriph_Templates/stm32f4xx_it.c
    @author  MCD Application Team
    @version V1.4.0
    @date    04-August-2014
    @brief   Main Interrupt Service Routines.
             This file provides template for all exceptions handler and
             peripherals interrupt service routine.
  ******************************************************************************
    @attention

    <h2><center>&copy; COPYRIGHT 2014 STMicroelectronics</center></h2>

    Licensed under MCD-ST Liberty SW License Agreement V2, (the "License");
    You may not use this file except in compliance with the License.
    You may obtain a copy of the License at:

           http://www.st.com/software_license_agreement_liberty_v2

    Unless required by applicable law or agreed to in writing, software
    distributed under the License is distributed on an "AS IS" BASIS,
    WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
    See the License for the specific language governing permissions and
    limitations under the License.

  ******************************************************************************
*/

/* Includes ------------------------------------------------------------------*/
#include "stm32f4xx_it.h"
#include "Drive_USART.h"
/** @addtogroup Template_Project
    @{
*/

/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
/* Private macro -------------------------------------------------------------*/
/* Private variables ---------------------------------------------------------*/
/* Private function prototypes -----------------------------------------------*/
/* Private functions ---------------------------------------------------------*/

/******************************************************************************/
/*            Cortex-M4 Processor Exceptions Handlers                         */
/******************************************************************************/

/**
    @brief  This function handles NMI exception.
    @param  None
    @retval None
*/
void NMI_Handler(void)
{
}

/**
    @brief  This function handles Hard Fault exception.
    @param  None
    @retval None
*/
void HardFault_Handler(void)
{
	/* Go to infinite loop when Hard Fault exception occurs */
	while (1)
	{
	}
}

/**
    @brief  This function handles Memory Manage exception.
    @param  None
    @retval None
*/
void MemManage_Handler(void)
{
	/* Go to infinite loop when Memory Manage exception occurs */
	while (1)
	{
	}
}

/**
    @brief  This function handles Bus Fault exception.
    @param  None
    @retval None
*/
void BusFault_Handler(void)
{
	/* Go to infinite loop when Bus Fault exception occurs */
	while (1)
	{
	}
}

/**
    @brief  This function handles Usage Fault exception.
    @param  None
    @retval None
*/
void UsageFault_Handler(void)
{
	/* Go to infinite loop when Usage Fault exception occurs */
	while (1)
	{
	}
}

/**
    @brief  This function handles SVCall exception.
    @param  None
    @retval None
*/
void SVC_Handler(void)
{
}

/**
    @brief  This function handles Debug Monitor exception.
    @param  None
    @retval None
*/
void DebugMon_Handler(void)
{
}

/**
    @brief  This function handles PendSVC exception.
    @param  None
    @retval None
*/
//void PendSV_Handler(void)
//{
//}

/**
    @brief  This function handles SysTick Handler.
    @param  None
    @retval None
*/
//void SysTick_Handler(void)
//{
// // TimingDelay_Decrement();
//}

/******************************************************************************/
/*                 STM32F4xx Peripherals Interrupt Handlers                   */
/*  Add here the Interrupt Handler for the used peripheral(s) (PPP), for the  */
/*  available peripheral interrupt handler's name please refer to the startup */
/*  file (startup_stm32f4xx.s).                                               */
/******************************************************************************/

/**
    @brief  This function handles PPP interrupt request.
    @param  None
    @retval None
*/
/*  void PPP_IRQHandler(void)
    {
    }*/

/**
    @}
*/
uint8_t clear2 = 0; 
uint32_t Datalen2;
uint8_t rcvcnt = 0;
void USART3_IRQHandler(void)//串口3接收中断
{
	uint16_t datalen;
	 
	if (USART_GetITStatus(USART3 , USART_IT_IDLE) != RESET)
	{		
		
		USART_ClearITPendingBit(USART3 , USART_IT_IDLE);	//必须先清除总线空闲中断标识，然后读一下数据寄存器，DMA接收才会正确（先读SR，然后读DR才能清除空闲中断标识）注意：这句必须要，否则不能够清除中断标志位。
		USART_ReceiveData(USART3);					//必须先清除总线空闲中断标识，然后读一下数据寄存器，DMA接收才会正确（先读SR，然后读DR才能清除空闲中断标识）注意：这句必须要，否则不能够清除中断标志位。
	
		datalen = (U3_RX_MAX+1)-DMA_GetCurrDataCounter(DMA1_Stream1);
		rcvcnt++;
//		u6_printf("\r\nrcvcnt:%d\r\n",rcvcnt);
//		u6_printf("datalen%d:%d",rcvcnt,datalen);
		if(datalen >63)
		{

			if(clear2 ==0)
				clear2 = 1;
			else 
				clear2 = 0;
		 if(datalen>100)
				clear2 = 0;

		}
		if(clear2 == 0&&datalen!=0)
		{	
				U3CB.URxCounter += (U3_RX_MAX+1)-DMA_GetCurrDataCounter(DMA1_Stream1);
				U3CB.pURxDataIN->pu8End = &U3_RxBuff[U3CB.URxCounter-1];
				Datalen2 = U3CB.pURxDataIN->pu8End - U3CB.pURxDataIN->pu8Start + 1;
				U3CB.pURxDataIN++;
				if(U3CB.pURxDataIN == U3CB.pURxDataEND)//尽头
				{
						U3CB.pURxDataIN = &U3CB.URxDataPtr[0];
				}
				if((U3_RX_SIZE-U3CB.URxCounter)>=U3_RX_MAX)//最大接收数据 - 已接收的数据 >=一次dma传输数据大小
				{
						U3CB.pURxDataIN->pu8Start = &U3_RxBuff[U3CB.URxCounter];
				}
				else//剩余的空间不够一次传输
				{
						U3CB.pURxDataIN->pu8Start = U3_RxBuff;
						U3CB.URxCounter = 0;
				}
			
					
				DMA_Cmd(DMA1_Stream1 , DISABLE);
				DMA_ClearFlag(DMA1_Stream1 , DMA_FLAG_TCIF1 | DMA_FLAG_FEIF1 | DMA_FLAG_DMEIF1 | DMA_FLAG_TEIF1 | DMA_FLAG_HTIF1);
				DMA_SetCurrDataCounter(DMA1_Stream1 , U3_RX_MAX+1);//重新设缓冲大小
				DMA1_Stream1->M0AR = (uint32_t)(U3CB.pURxDataIN->pu8Start);//从对应U6_RxBuff地址开始
				DMA_Cmd(DMA1_Stream1 , ENABLE);
		
		}	 

	}
} 

void DMA1_Stream3_IRQHandler(void) //串口3发送中断
{
	if(DMA_GetITStatus(DMA1_Stream3, DMA_IT_TCIF3) == SET)  
	{

		DMA_Cmd(DMA1_Stream3 , DISABLE);
		DMA_ClearFlag(DMA1_Stream3 , DMA_FLAG_TCIF3 | DMA_FLAG_FEIF3 | DMA_FLAG_DMEIF3 | DMA_FLAG_TEIF3 | DMA_FLAG_HTIF3);
		DMA_ClearITPendingBit(DMA1_Stream3, DMA_IT_TCIF3); 
		U3CB.UTxState = 0;     //发送状态设置为空闲
	}
}

void TIM1_UP_TIM10_IRQHandler(void) //PG15->H2  PA10->L2
{
	static u16 i=0;  
	if (TIM_GetITStatus(TIM1, TIM_IT_Update) != RESET)  //检查TIM2更新中断发生与否
	{	 
			 
		if(i > Wave_len / 2 | i < 1)
		{
				GPIOG->BSRRL=GPIO_Pin_15; 
				GPIOA->BSRRH=GPIO_Pin_10;
		}
		else
		{
			  GPIOG->BSRRH=GPIO_Pin_15;
				GPIOA->BSRRL=GPIO_Pin_10;
		}
		
		TIM1->CCR2 = (u16)(Wave_data[i++] );
			
		i %= Wave_len;	

		TIM_ClearITPendingBit(TIM1, TIM_IT_Update);  //清除TIM1更新中断标志	
	}
}

void DMA2_Stream0_IRQHandler()//ADC采集完成中断
{
	DMA_ClearFlag( DMA2_Stream0 , DMA_FLAG_TCIF0 );
	TIM_Cmd( TIM3 , DISABLE );
}


u16 UART4_RX_STA=0;
void UART4_IRQHandler(void)//串口3接收中断
{
	u8 res;	 
	if (USART_GetITStatus(UART4 , USART_IT_RXNE) != RESET)
	{		
		USART_ClearITPendingBit(UART4 , USART_IT_RXNE);
		res =USART_ReceiveData(UART4);	
		if(DataState == 0)
		{
				if(UART4_RX_STA<UART4_RX_SIZE)		//还可以接收数据
				{
					TIM_SetCounter(TIM4,0);//计数器清空        				 
					if(UART4_RX_STA==0)TIM4_Set(1);	 	//使能定时器4的中断,新的数据帧
					U4_RxBuff[UART4_RX_STA++]=res;		//记录接收到的值	 
				}else 
				{
					UART4_RX_STA|=1<<15;					//强制标记接收完成
				}			
		}

	}
}
void TIM4_IRQHandler(void)
{ 	
	if (TIM_GetITStatus(TIM4, TIM_IT_Update) != RESET)//是更新中断
	{	 	
		UART4_RX_STA|=1<<15;	//标记接收完成
		TIM_ClearITPendingBit(TIM4, TIM_IT_Update  );  //清除TIMx更新中断标志    
		TIM4_Set(0);			//关闭TIM4 
		DataState	 = 1; 
	}	    
}
/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
