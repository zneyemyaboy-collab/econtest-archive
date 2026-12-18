#ifndef __KEY_X_H
#define __KEY_X_H
#include "stm32f10x.h"                 // Device header
#include "delay.h"
#include "sys.h"
#include "lcd.h"

/******************************************************************************************/

// 枚举 按键名称
enum KEY_NAME
{
    KEY_NULL = 0,   // 无按键

    KEY_NUM1,
    KEY_NUM2,
    KEY_NUM3,
    KEY_A,

    KEY_NUM4,
    KEY_NUM5,
    KEY_NUM6,
    KEY_B,

    KEY_NUM7,
    KEY_NUM8,
    KEY_NUM9,
    KEY_C,

    KEY_STAR,   // 星号键
    KEY_NUM0,
    KEY_HASH,   // 井号键
    KEY_D,
};

// 宏定义 时钟分配
#define ROW1_CLK_ENABLE()   RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOF,ENABLE)
#define ROW2_CLK_ENABLE()   RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOF,ENABLE)
#define ROW3_CLK_ENABLE()   RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOF,ENABLE)
#define ROW4_CLK_ENABLE()   RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOF,ENABLE)

#define COL1_CLK_ENABLE()   RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOE,ENABLE)
#define COL2_CLK_ENABLE()   RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOE,ENABLE)
#define COL3_CLK_ENABLE()   RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOE,ENABLE)
#define COL4_CLK_ENABLE()   RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOE,ENABLE)

// 宏定义 端口分配
#define ROW1_Port_Base    GPIOF  
#define ROW2_Port_Base    GPIOF  
#define ROW3_Port_Base    GPIOF  
#define ROW4_Port_Base    GPIOF 

#define COL1_Port_Base    GPIOE
#define COL2_Port_Base    GPIOE
#define COL3_Port_Base    GPIOE
#define COL4_Port_Base    GPIOE

// 宏定义 引脚分配
#define ROW1_Pin        GPIO_Pin_0  
#define ROW2_Pin        GPIO_Pin_2  
#define ROW3_Pin        GPIO_Pin_4  
#define ROW4_Pin        GPIO_Pin_6 

#define COL1_Pin        GPIO_Pin_0 
#define COL2_Pin        GPIO_Pin_2 
#define COL3_Pin        GPIO_Pin_4 
#define COL4_Pin        GPIO_Pin_6 

#define ROW1_SET()        GPIO_WriteBit(ROW1_Port_Base, ROW1_Pin, Bit_SET)
#define ROW1_RESET()      GPIO_WriteBit(ROW1_Port_Base, ROW1_Pin, Bit_RESET)

#define ROW2_SET()        GPIO_WriteBit(ROW2_Port_Base, ROW2_Pin, Bit_SET)
#define ROW2_RESET()      GPIO_WriteBit(ROW2_Port_Base, ROW2_Pin, Bit_RESET)

#define ROW3_SET()        GPIO_WriteBit(ROW3_Port_Base, ROW3_Pin, Bit_SET)
#define ROW3_RESET()      GPIO_WriteBit(ROW3_Port_Base, ROW3_Pin, Bit_RESET)

#define ROW4_SET()        GPIO_WriteBit(ROW4_Port_Base, ROW4_Pin, Bit_SET)
#define ROW4_RESET()      GPIO_WriteBit(ROW4_Port_Base, ROW4_Pin, Bit_RESET)


#define COL1_READ()       GPIO_ReadInputDataBit(COL1_Port_Base, COL1_Pin)
        
#define COL2_READ()       GPIO_ReadInputDataBit(COL2_Port_Base, COL2_Pin)
        
#define COL3_READ()       GPIO_ReadInputDataBit(COL3_Port_Base, COL3_Pin)
        
#define COL4_READ()       GPIO_ReadInputDataBit(COL4_Port_Base, COL4_Pin)

/******************************************************************************************/

void Init_Key_4x4(void);
uint32_t Read_KeyBoard(void);
int Get_A_Num_4x4(void);
double Get_Double_KeyBoard(void);
void User_Key_GPIO_Init(void);
double Get_Double_KeyBoard_Position(u32 x,u32 y);

#endif



