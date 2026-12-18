#include "Delay/Delay.h"
#include "ti/driverlib/dl_dma.h"
#include "ti/driverlib/dl_gpio.h"
#include "ti/driverlib/m0p/dl_core.h"
#include "ti_msp_dl_config.h"
#include "stdio.h"
#include "string.h"
#include "MSPM0/clock.h"
#include "oled/OLED.h"
#include "Hardware/PWM/pwm.h"
unsigned char uart_data = 0;
uint8_t keynum,flagaaa=1;
uint16_t count=0;

uint16_t ADC0_VOL[4],ADC1_VOL[4];//，ADC0外设接底板1,3,5.ADC1接2,4,6


void Init_all()
{
     SYSCFG_DL_init();
     SysTick_Init();
    //清除定时器中断标志
    NVIC_ClearPendingIRQ(TIMER_0_INST_INT_IRQN);
    //使能定时器中断
    NVIC_EnableIRQ(TIMER_0_INST_INT_IRQN);

    DL_DMA_setSrcAddr(DMA, DMA_CH0_CHAN_ID,DL_ADC12_getFIFOAddress(ADC12_0_INST));
    DL_DMA_setDestAddr(DMA, DMA_CH0_CHAN_ID, (uint32_t) &ADC0_VOL[0]);
    DL_DMA_enableChannel(DMA, DMA_CH0_CHAN_ID);

    DL_DMA_setSrcAddr(DMA, DMA_CH1_CHAN_ID,DL_ADC12_getFIFOAddress(ADC12_1_INST));
    DL_DMA_setDestAddr(DMA, DMA_CH1_CHAN_ID, (uint32_t) &ADC1_VOL[0]);
    DL_DMA_enableChannel(DMA, DMA_CH1_CHAN_ID);

    DL_ADC12_startConversion(ADC12_1_INST);
    DL_ADC12_startConversion(ADC12_0_INST);
    OLED_Init();
  
}

int main(void)
{
    Init_all();
   
    while (1) 
    {
        //测试模外设应用
        OLED_Printf(1,0,OLED_8X16,"gogogogogogoog");
        OLED_Printf(0,20,OLED_8X16,"count: %4d",count);
        OLED_Update();
        printf("**************************************\r\n");
        printf("ADC1:%d\r\n",ADC0_VOL[0]);
        printf("ADC2:%d\r\n",ADC1_VOL[0]);
        printf("ADC3:%d\r\n",ADC0_VOL[1]);
        printf("ADC4:%d\r\n",ADC1_VOL[1]);
        printf("**************************************\n\n\n\n");

         delay_ms(500);

        PWM1_Out(0.3);
        PWM2_Out(0.4);
        PWM3_Out(0.5);
        PWM4_Out(0.6);
        PWM5_Out(0.7);
        PWM6_Out(0.8);  
            

    }
}

//定时器的中断服务函数 已配置为50微秒的周期
void TIMER_0_INST_IRQHandler(void)
{
    //如果产生了定时器中断
    switch( DL_TimerG_getPendingInterrupt(TIMER_0_INST) )
    {
            
        case DL_TIMER_IIDX_ZERO://如果是0溢出中断
           /*中断控制逻辑写这里*/
            //count=0;
             count++;           
            break;
        default://其他的定时器中断
            break;
    }
}

