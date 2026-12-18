#include "boot.h"
#include "W25Q128.h"

load_a load_A;        //函数指针load_A
u32 Xmodemcnt = 0;
/*-------------------------------------------------*/
/*函数名：BootLoader分支判断                       */
/*参  数：无                                       */
/*返回值：无                                       */
/*-------------------------------------------------*/

void BootLoader_Brance(void)
{
	if(BootLoader_Enter(20)==0){	
		if(OTA_Info.OTA_flag == OTA_SET_FLAG){       //判断OTA_flag是不是OTA_SET_FLAG定义的值，是的话进入if
			u6_printf("OTA更新\r\n");                //串口0输出信息
			LCD_DisplayString(30,150,24,"Be Updateing......");
			BootStaFlag |= UPDATA_A_FLAG;            //置位标志位，表明需要更新A区
			UpDataA.W25Q64_BlockNB = 0;              //W25Q64_BlockNB等于0，表明是OTA要更新A区		
		}else{                                       //判断OTA_flag是不是OTA_SET_FLAG定义的值，不是的话进入else
			u6_printf("跳转A分区\r\n");              //串口0输出信息
			LOAD_A(STM32_A_SADDR);                    //跳转到A区
		}
	}
	u6_printf("\r\n进入BootLoader命令行\r\n");           //串口0输出信息
	LCD_DisplayString(30,150,24,"Be Running......");
	BootLoader_Info();                               //串口输出命令行信息
}

/*-------------------------------------------------*/
/*函数名：判断是否进入BootLoader命令行             */
/*参  数：timeout ：超时时间                       */
/*返回值：1：进入  0：不进入                       */
/*-------------------------------------------------*/
uint8_t BootLoader_Enter(uint8_t timeout)
{
	u6_printf("%dms内，输入小写字母 w ,进入BootLoader命令行\r\n",timeout*100);   //串口0输出信息
	LCD_DisplayString(30,150,24,"Be Starting......");
	while(timeout--){                                                            //等待超时到0
		Delay_ms(100);                                                           //延时200ms
		if(U6_RxBuff[0] == 'w'){                                                 //串口收到的第一个字符必须是小写w，才进入if
			return 1;                                                            //返回1 进入BootLoader命令行 
		}
	}
	return 0;    //返回0 不进入BootLoader命令行     
 	
}

/*-------------------------------------------------*/
/*函数名：串口输出命令行信息                       */
/*参  数：无                                       */
/*返回值：无                                       */
/*-------------------------------------------------*/
void BootLoader_Info(void)
{ 
	u6_printf("\r\n");                           //串口0输出信息
	u6_printf("[1]擦除A区\r\n");                 //串口0输出信息
	u6_printf("[2]串口IAP下载A区程序\r\n");      //串口0输出信息
	u6_printf("[3]设置OTA版本号\r\n");           //串口0输出信息
	u6_printf("[4]查询OTA版本号\r\n");           //串口0输出信息
	u6_printf("[5]向外部Flash下载程序\r\n");     //串口0输出信息
	u6_printf("[6]使用外部Flash内程序\r\n");     //串口0输出信息
	u6_printf("[7]重启\r\n");
//	u6_printf("[8]设置连接服务端设备号\r\n");
//	u6_printf("[9]查看连接服务端设备号\r\n");
}

/*-------------------------------------------------*/
/*函数名：BootLoader处理串口数据                   */
/*参  数：data：数据指针      datalen：数据长度    */
/*返回值：无                                       */
/*-------------------------------------------------*/
u8 cm8_num = 0;
void BootLoader_Event(uint8_t *data, uint32_t datalen)
{                                                                            //temp用于版本号sscanf判断格式    i用于for循环
	u32 temp;
	if(BootStaFlag == 0)  
		NumEventDeal(data,datalen);//选择info里的数字
	else if(BootStaFlag&IAP_XMODEMD_FLAG) //如果 IAP_XMODEMD_FLAG 置位表示开始Xmodem协议接收数据
	{     
			Xmodemcnt = 0;
			if((datalen==133)&&(data[0]==0x01)&&((UpDataA.XmodemNB+1)%256==data[1]))
			{ 
					BootStaFlag &=~ IAP_XMODEMC_FLAG;                     //已经收到数据包了，所以清除 IAP_XMODEMC_FLAG，不再发送大写C
					UpDataA.XmodemCRC = Xmodem_CRC16(&data[3],128);        //计算本次接收的数据包数据的CRC
					if(UpDataA.XmodemCRC == data[131]*256 + data[132])
					{      //计算的CRC 和 接收的CRC 比较，一样说明正确，进入if
						memcpy(&UpDataA.Updatabuff[0],&data[3],128);  
						UpDataA.XmodemNB++;
						if(BootStaFlag&CMD5_XMODEM_FLAG)//下到w25q128
							W25Q128_Write(UpDataA.Updatabuff,(UpDataA.W25Q64_BlockNB)*64*1024+(UpDataA.XmodemNB-1)*128,128);
						else
							InFLASH_Byte_Write(STM32_A_SADDR+(UpDataA.XmodemNB-1)*128 ,UpDataA.Updatabuff,128); 
						u6_printf("\x06");    //正确，返回ACK给CRT软件
					}
					else                    //如果CRC校验错误，进入else
						u6_printf("\x15");    //返回NCK给CRT软件

			 }
			else if((datalen==1)&&(data[0]==0x04))
			{                              //如果收到1个字节数据 且 是0x04，进入if，说明收到EOT，表明数据已经发生完毕
					u6_printf("\x06");   	
					BootStaFlag &=~ IAP_XMODEMD_FLAG;                           //Xmodem接收完毕，清除标志位                                                     //判断如果不是命令5启动Xmodem的话，那就是串口IAP启动的，进入else
					Delay_ms(100); 
					u6_printf("download finished\r\n"); 
					u6_printf("NB:%d\r\n",UpDataA.XmodemNB); 			//延时                                       //返回ACK给CRT软件
				  if(BootStaFlag&CMD5_XMODEM_FLAG)       //是不是下入w25q128
					{
						BootStaFlag &=~ CMD5_XMODEM_FLAG;                       //清除CMD5_XMODEM_FLAG
						OTA_Info.Firelen[UpDataA.W25Q64_BlockNB] = UpDataA.XmodemNB * 128;   //计算并保存本次传输的程序大小 128单位是字节
						AT24C02_WriteOTAInfo();                                  //保存到24C02
						Delay_ms(100);                                          //延时
						BootLoader_Info(); 
					}
					else
						NVIC_SystemReset();  //重启			                                  			
			}
			else
				 u6_printf("\x15");
	}
	
	else if(BootStaFlag&SET_VERSION_FLAG)//进入分支，处理设置版本号事件
	{                              
			if(datalen==26)//VER-1.0.0-2023-02-20-12.00 //判断版本号长度是不是26，正确进入if
				{                                               
					if(sscanf((char *)data,"VER-%d.%d.%d-%d-%d-%d-%d.%d",&temp,&temp,&temp,&temp,&temp,&temp,&temp,&temp)==8)//判断版本号格式，正确进入if
						{  
								memset(OTA_Info.OTA_ver,0,32);                          //清除OTA_Info.OTA_ver缓冲区
								memcpy(OTA_Info.OTA_ver,data,26);                       //将串口发送过来的版本号拷贝到OTA_Info.OTA_ver缓冲区       
								AT24C02_WriteOTAInfo();                                  //写入24C02
								u6_printf("版本正确\r\n");                              //串口0输出信息
								BootStaFlag &=~ SET_VERSION_FLAG;                       //清除标志位
								BootLoader_Info();                                      //输出命令行信息
					  }
					else 
						u6_printf("版本号格式错误\r\n");                      //判断版本号格式错误，串口0提示
				}
			else 
					u6_printf("版本号长度错误:%d\r\n",datalen);                          //判断版本号长度错误，串口0提示
	}
	else if(BootStaFlag&CMD_5_FLAG)
	{                                    //进入分支，处理命令5，将程序文件写入W25Q64
		if(datalen==1)
		{                                                
			if((data[0]>=0x30)&&(data[0]<=0x39))//判断W25Q64的块标号，范围1~9，正确进入if
			{                       
				UpDataA.W25Q64_BlockNB = data[0] - 0x30;                //将块标号由字符1~9编号，转换成数字1~9
				BootStaFlag |= (IAP_XMODEMC_FLAG|IAP_XMODEMD_FLAG|CMD5_XMODEM_FLAG); //发送C标志；modem协议接收标志；下载入W25Q128标志
				UpDataA.XmodemTimer = 0;                                             
				UpDataA.XmodemNB= 0;                                     //准备Xmodem发送大写C
				OTA_Info.Firelen[UpDataA.W25Q64_BlockNB] = 0;            //程序大小变量清零
				W25Q128_Erase_Block(UpDataA.W25Q64_BlockNB);           //擦除相应的W25Q64块
				u6_printf("通过Xmodem协议，向外部Flash第%d个块下载程序，请使用bin格式文件\r\n",UpDataA.W25Q64_BlockNB); //串口0输出信息
				BootStaFlag &=~ CMD_5_FLAG;                                          //清除标志位
			}
			else 
				u6_printf("编号错误\r\n");                            //判断W25Q64的块标号，范围1~9，错误进入else，串口0输出信息
		}
		else 
			u6_printf("数据长度错误\r\n");                            //判断数据长度，不是1的话错误进入else，串口0输出信息
	}
	else if(BootStaFlag&CMD_6_FLAG)//使用W25Q128内的程序
	{                     //进入分支，处理命令6，使用W25Q64内的程序
		if(datalen==1)
		{                                    
			if((data[0]>=0x30)&&(data[0]<=0x39))//判断W25Q64的块标号，范围0~9，正确进入if
			{       
				UpDataA.W25Q64_BlockNB = data[0] - 0x30; //将块标号由字符1~9编号，转换成数字1~9
				BootStaFlag |= UPDATA_A_FLAG;            //A区需要更新标志
				BootStaFlag &=~ CMD_6_FLAG;              //清除标志位
			}
			else
				u6_printf("编号错误\r\n");             //判断W25Q64的块标号，范围1~9，错误进入else，串口0输出信息
		}
		else 
			u6_printf("数据长度错误\r\n");             //判断数据长度，不是1的话错误进入else，串口0输出信息
	}
}




void NumEventDeal(uint8_t *data, uint32_t datalen)
{
		                                                                //如果BootStaFlag等于0，没有任何事件，进入if，判断是哪个命令
		if((datalen==1)&&(data[0]=='1')){                                                  //如果数据长度1字节 且 是字符 1
			u6_printf("擦除A区\r\n");                                                      //串口0输出信息                                                   
			STM32_A_EraseFlash(STM32_A_SADDR,VoltageRange_3);                            //擦除A分区占用的扇区
		}
		else if((datalen==1)&&(data[0]=='2')){                                             //如果数据长度1字节 且 是字符 2
			u6_printf("通过Xmodem协议，串口IAP下载A区程序，请使用bin格式文件\r\n");        //串口0输出信息 
			STM32_A_EraseFlash(STM32_A_SADDR,VoltageRange_3);                             //擦除A分区占用的扇区  
			u6_printf("A区擦除\r\n");
			BootStaFlag |= (IAP_XMODEMC_FLAG|IAP_XMODEMD_FLAG);                            //置位 IAP_XMODEMC_FLAG 和 IAP_XMODEMD_FLAG 标志位
			UpDataA.XmodemTimer = 0;                                                       //Xmodem发送大写C 间隔时间变量清零
			UpDataA.XmodemNB= 0;                                                           //保持接收Xmodem协议数据包个数的变量清零
		}
		else if((datalen==1)&&(data[0]=='3')){                                             //如果数据长度1字节 且 是字符 3
			u6_printf("设置版本号\r\n");                                                   //串口0输出信息
			BootStaFlag |= SET_VERSION_FLAG;                                               //置位 SET_VERSION_FLAG 
		}
		else if((datalen==1)&&(data[0]=='4')){                                             //如果数据长度1字节 且 是字符 4
			u6_printf("查询版本号\r\n");                                                   //串口0输出信息
			AT24C02_ReadOTAInfo();                                                          //从24C02读取保持的数据
			u6_printf("版本号:%s\r\n",OTA_Info.OTA_ver);                                   //串口0输出信息
			BootLoader_Info();                                                             //串口输出命令行信息      
		}
		else if((datalen==1)&&(data[0]=='5')){                                             //如果数据长度1字节 且 是字符 5
			u6_printf("向外部Flash下载程序，输入需要使用的块编号（0~9）\r\n");             //串口0输出信息
			BootStaFlag |= CMD_5_FLAG;                                                     //置位 CMD_5_FLAG      
		}
		else if((datalen==1)&&(data[0]=='6')){                                             //如果数据长度1字节 且 是字符 6
			u6_printf("使用外部Flash内的程序，输入需要使用的块编号（0~9）\r\n");           //串口0输出信息
			BootStaFlag |= CMD_6_FLAG;                                                     //置位 CMD_6_FLAG 
		}
		else if((datalen==1)&&(data[0]=='7')){                                             //如果数据长度1字节 且 是字符 7
			u6_printf("重启\r\n");                                                         //串口0输出信息
			Delay_ms(100);                                                                 //延时
			NVIC_SystemReset(); 	                                                       //重启		
		}	
}
/*-------------------------------------------------*/
/*函数名：设置SP                                   */
/*参  数：addr：栈顶指针初始值                     */
/*返回值：无                                       */
/*-------------------------------------------------*/
__asm void MSR_SP(uint32_t addr)
{
	MSR MSP, r0        //addr的值加载到了r0通用寄存器，然后通过MSR指令，将通用寄存器r0的值写入到MSP主堆栈指针
	BX r14             //返回调用MSR_SP函数的主函数
}
/*-------------------------------------------------*/
/*函数名：跳转到A区                                */
/*参  数：addr：A区的起始地址                      */
/*返回值：无                                       */
/*-------------------------------------------------*/
void LOAD_A(uint32_t addr)
{
	if((*(uint32_t *)addr>=0x20000000)&&(*(uint32_t *)addr<=0x2001BFFF)){     //判断sp栈顶指针的范围是否合法，在对应型号的RAM控件范围内
		u6_printf("跳转A分区成功：%x\r\n",*(uint32_t *)addr);
		MSR_SP(*(uint32_t *)addr);                                            //设置SP
		load_A = (load_a)*(uint32_t *)(addr+4);                               //将函数指针load_A指向A区的复位向量
		BootLoader_Clear();                                                   //清除B区使用的外设
		load_A();                                                             //调用函数指针load_A，改变PC指针，从而转向A区的复位向量位置，完成跳转
	}else 
	{
		u6_printf("跳转A分区失败：%x\r\n",*(uint32_t *)addr);
		LCD_DisplayString(30,150,24,"Be Running......");
	}
		
	
}

void BootLoader_Clear(void)
{
	USART_DeInit(USART6);   //复位串口0
	GPIO_DeInit(GPIOG);     //复位GPIOA
	GPIO_DeInit(GPIOB);     //复位GPIOB
}
/*-------------------------------------------------*/
/*函数名：Xmodem_CRC16校验                         */
/*参  数：data：数据指针  datalen：数据长度        */
/*返回值：校验后的数据                             */
/*-------------------------------------------------*/
uint16_t Xmodem_CRC16(uint8_t *data, uint32_t datalen){
	
	uint8_t i;                                               //用于for循环
	uint16_t Crcinit = 0x0000;                               //Xmdoem CRC校验的初始值，必须是0x0000
	uint16_t Crcipoly = 0x1021;                              //Xmdoem CRC校验的多项式，必须是0x1021
	
	while(datalen--){                                        //根据datalen大小，有多少字节循环多少次
		Crcinit = (*data << 8) ^ Crcinit;                    //先将带校验的字节，挪到高8位
		for(i=0;i<8;i++){                                    //每个字节8个二进制位，循环8次
			if(Crcinit&0x8000)                               //判断BIT15是1还是0,是1的话，进入if
				Crcinit = (Crcinit << 1) ^ Crcipoly;         //是1的话，先左移，再异或多项式
			else                                             //判断BIT15是1还是0,是0的话，进入else
				Crcinit = (Crcinit << 1);                    //是0的话，只左移
		}
		data++;                                              //下移，计算一个字节数据
	}
	return Crcinit;                                          //返回校验后的数据
}
