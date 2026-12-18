#ifndef __KEY_H
#define __KEY_H

#define KEY0   GPIO_ReadInputDataBit(GPIOA,GPIO_Pin_0)//读取按键(KEY0)
#define KEY2   GPIO_ReadInputDataBit(GPIOA,GPIO_Pin_2)//读取按键(KEY2)
#define KEY3   GPIO_ReadInputDataBit(GPIOA,GPIO_Pin_3)//读取按键(KEY3)
#define KEY4   GPIO_ReadInputDataBit(GPIOA,GPIO_Pin_4)//读取按键(KEY4)
#define KEY5   GPIO_ReadInputDataBit(GPIOA,GPIO_Pin_5)//读取按键(KEY5)


void Key0_Init(void);
void Key2_Init(void);
void Key3_Init(void);
void Key4_Init(void);
void Key5_Init(void);


uint8_t Key0_GetNum(void);


#endif
