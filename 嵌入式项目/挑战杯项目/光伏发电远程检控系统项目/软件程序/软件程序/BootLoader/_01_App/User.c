/* ****************************
 * Project description:
 *
 * A Project empty template file
 *
 * Author: 创新基地 -> 2019 Mao
 *
 * Creation Date: 2021/09/05
 *
 * UpDate: 
 * 1-> 加入了多个驱动程序
 * 3-> 新增部分注释
 * Update date: 2021/11/03
 * ****************************/

/* ***************************** Include & Define Part     	*****************************
 * 头文件声明及宏定义区
 * */
#include "User.h"

/* ***************************** Variable definition Part   *****************************
 * 变量定义区
 * */

//uint16_t datalen = 0;
OTA_InfoCB OTA_Info;          //保存在24C02内的OTA信息相关的结构体
UpDataA_CB UpDataA;           //A区更新用到的结构体
uint32_t BootStaFlag;         //记录全局状态标志位
/* ***************************** Main Part                  *****************************
 * 主函数区
 * */
void User_main(void)
{ 
	u16 i,j;
	 u8 _led_cnt = 0;

	Init_All();
	while(1)
	{
		LCD_DisplayNum(30,30,_led_cnt,5,24,0);
		_led_cnt = (_led_cnt + 1)%255;
		
//		if(BootStaFlag&IAP_XMODEMD_FLAG)
//		{
//			Xmodemcnt = (Xmodemcnt+1)%1000;
//			if(Xmodemcnt>500)
//				u6_printf("\x15");
//			LCD_DisplayNum(30,50,UpDataA.XmodemNB,5,24,0);
//			
//		}
			
		if(U6CB.pURxDataOUT != U6CB.pURxDataIN)
			{         
				//IN 和 OUT不相等的时候进入if，说明缓冲区有数据了		
				BootLoader_Event(U6CB.pURxDataOUT->pu8Start,U6CB.pURxDataOUT->pu8End - U6CB.pURxDataOUT->pu8Start + 1);        //调用BootLoader_Event处理数据
				U6CB.pURxDataOUT++;                                                                                 //OUT后挪
				if(U6CB.pURxDataOUT == U6CB.pURxDataEND)
					{                                                            //如果挪到了END标记的最后一个成员，进入if
							U6CB.pURxDataOUT = &U6CB.URxDataPtr[0];                                                         //重新回到数组0号成员
					}
			}
		/*--------------------------------------------------*/
		/*                 Xmodem协议发送C                  */
		/*--------------------------------------------------*/
		if(BootStaFlag&IAP_XMODEMC_FLAG){     //如果IAP_XMODEMC_FLAG标志位置位，表明需要发送C
			if(UpDataA.XmodemTimer>=100){     //计算间隔时间，到时进入if
				u6_printf("C");               //发送C
				UpDataA.XmodemTimer = 0;      //清除计算间隔时间的变量
			}
			UpDataA.XmodemTimer++;            //计算间隔时间的变量++
		}		
		/*--------------------------------------------------*/
		/*        UPDATA_A_FLAG置位，表明需要更新A区        */
		/*--------------------------------------------------*/
		if(BootStaFlag&UPDATA_A_FLAG){
			u6_printf("长度%d字节\r\n",OTA_Info.Firelen[UpDataA.W25Q64_BlockNB]);          //串口0输出信息
			if(OTA_Info.Firelen[UpDataA.W25Q64_BlockNB] % 4 == 0)
			{                         //判断长度是否是4的整数倍，是的话进入if//Xmodem一次传128字节
				STM32_A_EraseFlash(STM32_A_SADDR,VoltageRange_3);                         //擦除A区FLASH
				for(i=0;i<=OTA_Info.Firelen[UpDataA.W25Q64_BlockNB]/128;i++)
				{    
					W25Q128_Read(UpDataA.Updatabuff,(UpDataA.W25Q64_BlockNB)*64*1024+i*128,128);
					for(j = 0;j<128;j++)
					{
							if(j%16==0)
								u6_printf("\r\n");
							u6_printf("%02x ",UpDataA.Updatabuff[j]);
					}		
					InFLASH_Byte_Write(STM32_A_SADDR+i*128 ,UpDataA.Updatabuff,128);    //写入到单片机A区相应的扇区
					u6_printf("\r\n下载进度：%.2f %\r\n",i*100.0/(OTA_Info.Firelen[UpDataA.W25Q64_BlockNB]/128));
				}
				if(UpDataA.W25Q64_BlockNB == 0)//如果W25Q64_BlockNB是0，表示是OTA更新A区，进入if
				{   
					OTA_Info.OTA_flag = 0;         //设置OTA_flag，只要不是OTA_SET_FLAG定义的值即可
					AT24C02_WriteOTAInfo();         //写入24C02内保存
				}
				u6_printf("A区更新完毕\r\n");      
				NVIC_SystemReset();                //重启
			}else{                                 //判断长度是否是4的整数倍，不是的话进入else
				u6_printf("长度错误\r\n");         
				BootStaFlag &=~ UPDATA_A_FLAG;     //清除UPDATA_A_FLAG标志位
			}
		}
		
			delay_ms(10);
	}
			
		
}


/* ***************************** Initialization Part        *****************************
 * 初始化函数区
 * */

// 初始化全部 参数：无
void Init_All()
{
	IIC_Init();//AT24C02
	W25Q128_Init();
	while(AT24C02_Test())
	{
	 u6_printf("24C02 Check Failed!\r\n");
	 delay_ms(500);
	 u6_printf("Please Check!\r\n ");
	 delay_ms(500);
	}
	AT24C02_ReadOTAInfo(); 
	BootLoader_Brance();     //分支判断 

}





