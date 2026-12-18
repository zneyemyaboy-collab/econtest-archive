#ifndef __OLED_H__
#define __OLED_H__

#include "sys.h"
#include "stdlib.h"	



//OLED模式设置
//0:4线串行模式
//1:并行8080模式
//2:IIC模式
#define OLED_MODE 0


#define SIZE 16
#define XLevelL		0x00
#define XLevelH		0x10
#define Max_Column	128
#define Max_Row		64
#define	Brightness	0xFF 
#define X_WIDTH 	128
#define Y_WIDTH 	64


#if OLED_MODE==0
//OLDE-SPI4线控制管脚定义
#define OLED_CS   PDout(4)	
#define OLED_DC   PDout(3)	
#define OLED_RST  PDout(2)
#define OLED_SDA  PDout(1)  //d1   
#define OLED_SCL  PDout(0)   //d0   

#endif


#if OLED_MODE==1
//OLDE-8080总线控制管脚定义
#define OLED_CS   PBout(3)	
#define OLED_DC   PBout(4)	
#define OLED_RST  PBout(5)
#define OLED_SDA  PBout(6)  //d1   
#define OLED_SCL  PBout(7)   //d0   

#define OLED_DATA_OUT(x) GPIO_Write(GPIOC,x);//输出
#endif


#if OLED_MODE==2
//OLDE-IIC总线控制管脚定义
#define OLED_SCLK_Clr() GPIO_ResetBits(GPIOB,GPIO_Pin_3)//SCL
#define OLED_SCLK_Set() GPIO_SetBits(GPIOB,GPIO_Pin_3)

#define OLED_SDIN_Clr() GPIO_ResetBits(GPIOB,GPIO_Pin_4)//SDA
#define OLED_SDIN_Set() GPIO_SetBits(GPIOB,GPIO_Pin_4)



#endif


 		     
#define OLED_CMD  0	//写命令
#define OLED_DATA 1	//写数据		    						  



//OLED控制用函数
void OLED_WR_Byte(u8 dat,u8 cmd);	    
void OLED_Display_On(void);
void OLED_Display_Off(void);
void OLED_Set_Pos(unsigned char x, unsigned char y);	   							   		    
void OLED_Init(void);
void OLED_Refresh_Gram(void);
void OLED_Clear(void);
void OLED_DrawPoint(u8 x,u8 y,u8 t);
void OLED_Fill(u8 x1,u8 y1,u8 x2,u8 y2,u8 dot);
void OLED_ShowChar(u8 x,u8 y,u8 chr,u8 size,u8 mode);
void OLED_ShowNum(u8 x,u8 y,u32 num,u8 len,u8 size);
void OLED_ShowString(u8 x,u8 y,const u8 *p,u8 size); 
void OLED_ShowFontHZ(u8 x,u8 y,u8 pos,u8 size,u8 mode);
void OLED_DrawBMP(u8 x0, u8 y0,u8 x1, u8 y1,u8 BMP[]);
void OLED_ShowFloat(u8 x,u8 y,float num,u8 len1,u8 len2,u8 size);
void fill_picture(unsigned char fill_Data);
void IIC_Start(void);
void IIC_Stop(void);
void Write_IIC_Command(unsigned char IIC_Command);
void Write_IIC_Data(unsigned char IIC_Data);
void Write_IIC_Byte(unsigned char IIC_Byte);
void IIC_Wait_Ack(void);


#endif

