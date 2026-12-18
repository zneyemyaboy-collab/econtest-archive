#include "SPI_Init.h"

void EPD_GPIOInit(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOD_CLK_ENABLE();
	
	GPIO_InitStructure.Pin=EPD_SCL_GPIO_PIN;
    GPIO_InitStructure.Mode = GPIO_MODE_OUTPUT_PP;      // 推挽输出
    GPIO_InitStructure.Pull = GPIO_PULLUP;              // 上拉
    GPIO_InitStructure.Speed = GPIO_SPEED_FREQ_HIGH;;     // 低速
	HAL_GPIO_Init(EPD_SCL_GPIO_PORT,&GPIO_InitStructure);
	
	GPIO_InitStructure.Pin=EPD_SDA_GPIO_PIN;
    GPIO_InitStructure.Mode = GPIO_MODE_OUTPUT_PP;      // 推挽输出
    GPIO_InitStructure.Pull = GPIO_PULLUP;              // 上拉
    GPIO_InitStructure.Speed = GPIO_SPEED_FREQ_HIGH;;     // 低速
	HAL_GPIO_Init(EPD_SDA_GPIO_PORT,&GPIO_InitStructure);
	
	GPIO_InitStructure.Pin=EPD_RES_GPIO_PIN;
    GPIO_InitStructure.Mode = GPIO_MODE_OUTPUT_PP;      // 推挽输出
    GPIO_InitStructure.Pull = GPIO_PULLUP;              // 上拉
    GPIO_InitStructure.Speed = GPIO_SPEED_FREQ_HIGH;;     // 低速
	HAL_GPIO_Init(EPD_RES_GPIO_PORT,&GPIO_InitStructure);
	
	GPIO_InitStructure.Pin=EPD_DC_GPIO_PIN;
    GPIO_InitStructure.Mode = GPIO_MODE_OUTPUT_PP;      // 推挽输出
    GPIO_InitStructure.Pull = GPIO_PULLUP;              // 上拉
    GPIO_InitStructure.Speed = GPIO_SPEED_FREQ_HIGH;;     // 低速
	HAL_GPIO_Init(EPD_DC_GPIO_PORT,&GPIO_InitStructure);
	
	GPIO_InitStructure.Pin=EPD_CS_GPIO_PIN;
    GPIO_InitStructure.Mode = GPIO_MODE_OUTPUT_PP;      // 推挽输出
    GPIO_InitStructure.Pull = GPIO_PULLUP;              // 上拉
    GPIO_InitStructure.Speed = GPIO_SPEED_FREQ_HIGH;     // 低速
	HAL_GPIO_Init(EPD_CS_GPIO_PORT,&GPIO_InitStructure);
	
	GPIO_InitStructure.Pin=EPD_BUSY_GPIO_PIN;
  GPIO_InitStructure.Pin =GPIO_MODE_INPUT; ;
  GPIO_InitStructure.Pull = GPIO_PULLUP;              // 上拉
	GPIO_InitStructure.Speed = GPIO_SPEED_FREQ_HIGH;
	HAL_GPIO_Init(EPD_BUSY_GPIO_PORT,&GPIO_InitStructure);
	
}


void EPD_WR_Bus(u8 dat)
{
	u8 i;
	EPD_CS_Clr();
	for(i=0;i<8;i++)
	{
		EPD_SCL_Clr();
		if(dat&0x80)
		{
			EPD_SDA_Set();
		}
		else
		{
			EPD_SDA_Clr();
		}
		EPD_SCL_Set();
		dat<<=1;
	}
	EPD_CS_Set();	
}

void EPD_WR_REG(u8 reg)
{
	EPD_DC_Clr();
	EPD_WR_Bus(reg);
	EPD_DC_Set();
}
void EPD_WR_DATA8(u8 dat)
{
	EPD_DC_Set();
	EPD_WR_Bus(dat);
	EPD_DC_Set();
}





