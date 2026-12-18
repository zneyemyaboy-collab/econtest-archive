
#include "App_U6.h"


void U6_main(void)
{
	//Init_All();
	
	while(1)
	{
		u3_printf("GO\r\n");
			if(U6CB.pURxDataOUT != U6CB.pURxDataIN)
			{         
				//IN 和 OUT不相等的时候进入if，说明缓冲区有数据了
				//LCD_DisplayNum(30,30,BootStaFlag,5,24,0);
				//LCD_DisplayNum(30,60,U6CB.pURxDataOUT->pu8End - U6CB.pURxDataOUT->pu8Start + 1,5,24,0);
				LCD_DisplayNum(30,60,Datalen,5,24,0);
//				LCD_DisplayNum(30,120,U6CB.pURxDataOUT->pu8Start - 0x20016,5,24,0);
				
				BootLoader_Event(U6CB.pURxDataOUT->pu8Start,Datalen);        //调用BootLoader_Event处理数据
				Datalen = 0;
				//u6_printf("\x06");
				U6CB.pURxDataOUT++;                                                                                 //OUT后挪
				if(U6CB.pURxDataOUT == U6CB.pURxDataEND)
					{                                                            //如果挪到了END标记的最后一个成员，进入if
							U6CB.pURxDataOUT = &U6CB.URxDataPtr[0];                                                         //重新回到数组0号成员
					}
			}

		delay_ms(10);
	}
}


// 初始化全部 参数：无
//void Init_All()
//{
//	uint32_t buf[2],d[2] = {0x01010101,1300};
//	uint8_t dd[4] = {0x01,0x01,0x01,0x01};
//	uint32_t buff;
//	IIC_Init();
//	W25Q128_Init();
//	while(AT24C02_Test())
//	{
//	 u6_printf("24C02 Check Failed!\r\n");
//	 delay_ms(500);
//	 u6_printf("Please Check!\r\n ");
//	 delay_ms(500);
//	}
//	AT24C02_ReadOTAInfo(); 
//	BootLoader_Brance();     //分支判断
//}
