/* ****************************
 * Project description:
 *
 * A Project empty template file
 *
 * Author: 创新基地 -> 2019 Mao
 *
 * Creation Date: 2024/3/10

 * Update date: 2024/4/20
 * ****************************/

/* ***************************** Include & Define Part     	*****************************
 * 头文件声明及宏定义区
 * */
#include "User.h"

/* ***************************** Variable definition Part   *****************************
 * 变量定义区
 * */
OTA_InfoCB OTA_Info;          //保存在24C02内的OTA信息相关的结构体
UpDataA_CB UpDataA;           //A区更新用到的结构体
uint32_t BootStaFlag;         //记录全局状态标志位
double Vol=0,Cur=0,Power=0,SPower=0,PowerF=0,E_con=0,theta = 0;
u32 ota_cnt = 0;
u8 ota_down_cnt = 0;
u32 Tcpcnt = 0;
u8 DataState = 0;
/* ***************************** Main Part                  *****************************
 * 主函数区
 * */
void User_main(void)
{ 
	u16 i,U4DataLen;
	u16 cnt = 0,subcnt = 1,submaxnum = 10;
	char topic[100],data[200];
	Init_All();
	KEY_Init(); 
	BootStaFlag |= TCP_EVENT;
	u3_printf("AT+RESET\r\n");
	LCD_DisplayString(30,260,24,"Be Linking......");
	while(1)
	{
		key_scan(0);	

		if(keydown_data==KEY0_DATA)   //key0接通线路
		{
			PBout(14) = 1;
			PBout(15) = 1;
		}
		if(key_tem==KEY1_DATA)  //断开线路
		{
			PBout(14) = 0;
			PBout(15) = 0;
		}
			
			if(BootStaFlag&OTA_EVENT)//在ota升级中
			{
				ota_cnt++;
				if(ota_cnt>1000)//十秒内没收到reply重新请求ota
				{
					OTA_Download_Request(Aliyun_mqtt.downlen,(Aliyun_mqtt.num - 1)*256);
					ota_cnt = 0;
					ota_down_cnt++;
				}
				if(ota_down_cnt==10)//重复请求十次
				{
					u6_printf("下载失败，准备重启\r\n");  
					PDout(8) = 1;
					delay_ms(1000);
					step = 0;
					Tcpcnt = 0;
					waitcnt = 0;
					BootStaFlag = TCP_EVENT;
					PDout(8) = 0;
					//NVIC_SystemReset();   
				}
					
			}
			if((UART4_RX_STA&0x8000))//串口4接收一帧数据
			{				
				U4DataLen=UART4_RX_STA&0x3fff;//得到此次接收到的数据长度
				if(U4DataLen==24&&U4_RxBuff[1]==0x5a)//判断数据是否为HLW8032数据
				{
					Data_Processing();//数据处理	
				}
				UART4_RX_STA=0;//清零接收标志
				DataState = 0;
			}
			
			if(U3CB.pURxDataOUT != U3CB.pURxDataIN)
			{         
				if(!(BootStaFlag&OTA_EVENT))
				{
						u6_printf("\r\n本次接收数据len = %d\r\n",U3CB.pURxDataOUT->pu8End - U3CB.pURxDataOUT->pu8Start + 1);
						for(i = 0;i<U3CB.pURxDataOUT->pu8End - U3CB.pURxDataOUT->pu8Start + 1;i++)
								u6_printf("%c",U3CB.pURxDataOUT->pu8Start[i]);//
//					for(i = 0;i<U3CB.pURxDataOUT->pu8End - U3CB.pURxDataOUT->pu8Start + 1;i++)
//							u6_printf("%02x ",U3CB.pURxDataOUT->pu8Start[i]);
				}
				U2_Event(U3CB.pURxDataOUT->pu8Start,U3CB.pURxDataOUT->pu8End - U3CB.pURxDataOUT->pu8Start + 1);
				Datalen2 = 0;
				U3CB.pURxDataOUT++;                                                                                 //OUT后挪
				if(U3CB.pURxDataOUT == U3CB.pURxDataEND)
					{                                                            //如果挪到了END标记的最后一个成员，进入if
							U3CB.pURxDataOUT = &U3CB.URxDataPtr[0];                                                         //重新回到数组0号成员
					}
			}
			
			if((U3CB.pUTxDataOUT != U3CB.pUTxDataIN)&&(U3CB.UTxState == 0))//IN 和 OUT不相等 且 发送DMA空闲上一个发送完成
				{                                          
				
					if(!(BootStaFlag&OTA_EVENT))
					{
						u6_printf("本次发送%d字节数据\r\n", U3CB.pUTxDataOUT->pu8End - U3CB.pUTxDataOUT->pu8Start + 1); //输出参考消息
						for(i=0;i<U3CB.pUTxDataOUT->pu8End - U3CB.pUTxDataOUT->pu8Start + 1;i++)
							//u6_printf("%02x ",U3CB.pUTxDataOUT->pu8Start[i]);	
							u6_printf("%c",U3CB.pUTxDataOUT->pu8Start[i]);	
						u6_printf("\r\n\r\n");
					}
					U3CB.UTxState = 1; //设置发送忙碌
					DMA1_Stream3->M0AR = (uint32_t)(U3CB.pUTxDataOUT->pu8Start);                         //配置新的发送起始地址
					DMA_SetCurrDataCounter(DMA1_Stream3 , U3CB.pUTxDataOUT->pu8End - U3CB.pUTxDataOUT->pu8Start + 1);
					DMA_Cmd(DMA1_Stream3 , ENABLE);                  //开启通道,开始发送                        
					U3CB.pUTxDataOUT++;                               
						if(U3CB.pUTxDataOUT == U3CB.pUTxDataEND){      //如果挪到了END标记的最后一个成员，进入if
							U3CB.pUTxDataOUT = &U3CB.UTxDataPtr[0];       //重新回到数组0号成员
					}
				}
				
#if 1 //sub与pub
		if(!(BootStaFlag&OTA_EVENT))
		{
			//订阅
			if(BootStaFlag&SUB_EVENT)	
			{
				cnt = (cnt+1)%6000;
				if(cnt/100==2&&step >= 10)//两秒发一次
					{
						cnt = 1;
						Subcribe_All();		
					  subcnt++;
						if(subcnt>submaxnum)
						{
							PDout(8) = 1;
							delay_ms(1000);
						  step = 0;
							Tcpcnt = 0;
							waitcnt = 0;
							BootStaFlag = TCP_EVENT;
							PDout(8) = 0;
							//NVIC_SystemReset();//卡了，重启
						}
							
						if(BootStaFlag&PUSH_EVENT)
						{
							cnt = 300;
							LCD_DisplayString(150,190,24,"                   ");
							LCD_DisplayString(150,220,24,"                   ");
							LCD_DisplayString(30,260,24,"                   ");
						}
							
					}
			}
			 //发布
			if(BootStaFlag&PUSH_EVENT)	
			{
				cnt++;
				if(cnt>500&&step == 9)//每2秒上报一次
					{
							cnt = 0;
							delay_ms(2000);
							u6_printf("Publish\r\n");
							sprintf(topic,"/sys/%s/%s/thing/event/property/post",PRODUCT_KEY,DEVICE_NAME);
							sprintf(data,"{\"params\":{\"Current\":%lf,\"Voltage\":%lf,\"APower\":%lf,\"E_con\":%lf,\"SPower\":%lf,\"PowerF\":%lf,\"phase\":%lf}}",Cur,Vol,Power,E_con,SPower,PowerF,theta);
							MQTT_PublishDataQs0(topic,data);
							delay_ms(1000);
					}	
			}
		}
	
#endif	
		//重连
			if(BootStaFlag&TCP_EVENT)
			{
					LCD_DisplayString(30,260,24,"Be Linking......");
					LCD_DisplayNum(150,220,Tcpcnt/100,5,16,0);
				  LCD_DisplayNum(150,190,step+1,5,16,0);
					Tcpcnt++;
					if(Tcpcnt>11000)//连接时间不能超过两分钟120s
					{
							PDout(8) = 1;
						  delay_ms(1000);
						  step = 0;
							Tcpcnt = 0;
						  waitcnt = 0;
							BootStaFlag = TCP_EVENT;
							PDout(8) = 0;

//						if(BootStaFlag&Int_OK)//连上网后卡了
//						{
//							//NVIC_SystemReset();
//							u3_printf("AT+RESET\r\n");
//							PDout(8) = 1;
//							PDout(8) = 0;
//							step = 0;
//							Tcpcnt = 0;
//							waitcnt = 0;
//						}
//							
//						else//没连上网卡了
//						{
//							u3_printf("AT+RESET\r\n");
//							PDout(8) = 1;
//							PDout(8) = 0;
//							step = 0;
//							Tcpcnt = 0;
//							waitcnt = 0;
//						}
						  
					}
					if(step == 8&&Tcpcnt>=1000)//发connect超过10s没结果
					{
							PDout(8) = 1;
						 delay_ms(1000);
						  step = 0;
							Tcpcnt = 0;
							waitcnt = 0;
						  BootStaFlag = TCP_EVENT;
							PDout(8) = 0;
						//NVIC_SystemReset();	
//						u3_printf("AT+RESET\r\n");
//						step = 0;
//						Tcpcnt = 0;
//						waitcnt = 0;
					}	
					else if(step ==0&&Tcpcnt>=1000)//发送AT+RESET超过10s没结果
					{
							PDout(8) = 1;
						  delay_ms(1000);
						  step = 0;
							Tcpcnt = 0;
							waitcnt = 0;
							PDout(8) = 0;
//						u3_printf("AT+RESET\r\n");
//						step = 0;
//						Tcpcnt = 0;
//						waitcnt = 0;
					}					
					else if(step <=7&&Tcpcnt>=1500)//连接tcp超过15s没结果(没连上网)
					{
							PDout(8) = 1;
					  	delay_ms(1000);
						  step = 0;
							Tcpcnt = 0;
						  waitcnt = 0;
							BootStaFlag = TCP_EVENT;
							PDout(8) = 0;
//						u3_printf("AT+RESET\r\n");
//						step = 0;
//						Tcpcnt = 0;
//						waitcnt = 0;
					}
			}

			delay_ms(10);
	}
				
}


void Data_Processing()
{
	static u8 k=0;
	static u16 old_reg=0;
		char topic[100],data[200];
	
	u32 VP_REG=0,V_REG=0,CP_REG=0,C_REG=0,PP_REG=0,P_REG=0,PF_COUNT=0,PF=0;
	
	if(U4_RxBuff[0]!=0xaa)//芯片误差修正功能正常，参数正常
	{
		VP_REG=U4_RxBuff[2]*65536+U4_RxBuff[3]*256+U4_RxBuff[4];//计算电压参数寄存器
		V_REG=U4_RxBuff[5]*65536+U4_RxBuff[6]*256+U4_RxBuff[7];//计算电压寄存器
		Vol=(VP_REG/V_REG)*1.88;//计算电压值，1.88为电压系数，根据所采用的分压电阻大小来确定
		//u6_printf("Vol:%0.2fV; ",Vol2);
		LCD_ShowNumstring(10,40,24,Vol,"Vol:%.2lfv     ");
		
		CP_REG=U4_RxBuff[8]*65536+U4_RxBuff[9]*256+U4_RxBuff[10];//计算电流参数寄存器
		C_REG=U4_RxBuff[11]*65536+U4_RxBuff[12]*256+U4_RxBuff[13];//计算电流寄存器
		Cur=((CP_REG*100)/C_REG)/100.0;//计算电流值
		//u6_printf("Current:：%0.3fA; ",Cur2);
		LCD_ShowNumstring(10,70,24,Cur,"Current:%.2lfA     ");
		//u6_printf(" %X ",U4_RxBuff[0]);
		
		if(U4_RxBuff[0]>0xf0)//判断实时功率是否未溢出
		{
			LCD_ShowNumstring(10,130,24,1,"No Device!      ");
			//u6_printf("no device!");
		}
		else
		{
			PP_REG=U4_RxBuff[14]*65536+U4_RxBuff[15]*256+U4_RxBuff[16];//计算功率参数寄存
			P_REG=U4_RxBuff[17]*65536+U4_RxBuff[18]*256+U4_RxBuff[19];//计算功率寄存器
			Power=(PP_REG/P_REG)*1.88*1;//计算有效功率
			SPower = Vol*Cur;//计算视在功率
			PowerF = Power/SPower;//计算视在功率
			theta = acos(PowerF)*180/PI;
			//u6_printf("Power:%0.2fW; ",Power2);
			LCD_ShowNumstring(10,130,24,Power,"APower:%.2lfw    ");
			LCD_ShowNumstring(10,160,24,SPower,"SPower:%.2lfw    ");
			LCD_ShowNumstring(10,190,24,PowerF,"PF:%.2lf    ");
			LCD_ShowNumstring(10,220,24,theta,"phase:%.2lf    ");
		}
		
		if((U4_RxBuff[20]&0x80)!=old_reg)//判断数据更新寄存器最高位有没有翻转
		{
			k++;
			old_reg=U4_RxBuff[20]&0x80;
		}
		PF=(k*65536)+(U4_RxBuff[21]*256)+U4_RxBuff[22];//计算已用电量脉冲数
		PF_COUNT=((100000*3600)/(PP_REG*1.88))*10000;//计算1度电对应的脉冲数量
		E_con=((PF*10000)/PF_COUNT)/10000.0;//计算已用电量
		//u6_printf(" %d %d ",PF,PF_COUNT);
		//u6_printf("E_con:%0.4f°\r\n",E_con);
		LCD_ShowNumstring(10,100,24,E_con,"E_con:%.2lf%     ");
	}
	else//芯片误差修正功能失效
	{
		Vol = -1;Cur = -1;Power= -1;E_con = -1;
		u6_printf("data error\r\n");
		LCD_ShowNumstring(10,40,24,1,"Data Error     ");
		LCD_ShowNumstring(10,70,24,1,"Data Error     ");
		LCD_ShowNumstring(10,100,24,1,"Data Error     ");
		LCD_ShowNumstring(10,130,24,1,"Data Error     ");
	}
	
	if(Vol<100||Cur>5||Power>200)
	{
		PBout(15) = 0;
		PBout(14) = 0;//保护
	}
		
}
void Subcribe_All(void)
{
		char topic[100];
		char temp[128];
			 if(step == 20)//版本号设置
				{
					memset(temp,0,128);     
					sprintf(topic,"/ota/device/inform/%s/%s",PRODUCT_KEY,DEVICE_NAME);					//清空缓冲区
					sprintf(temp,"{\"id\": \"1\",\"params\": {\"version\": \"%s\"}}",OTA_Info.OTA_ver);  //构建数据
					MQTT_PublishDataQs1(topic,temp); 
					step = 21;
					//delay_ms(1000);
					//u3_sdata(U3SendDataBuf,U3SendDatalen);
				}
			else if(step == 21)
				{
					u6_printf("StartSubcribe1\r\n");
					sprintf(topic,"/sys/%s/%s/thing/config/push",PRODUCT_KEY,DEVICE_NAME);
					MQTT_SubcribPack(topic);
//					step=step-10+1;
					//delay_ms(1000);
				}
				else if(step == 22)
				{
					u6_printf("StartSubcribe2\r\n");
					sprintf(topic,"/sys/%s/%s/thing/service/property/set",PRODUCT_KEY,DEVICE_NAME);
					MQTT_SubcribPack(topic);
					//delay_ms(1000);
				}
				else if(step == 23)
				{
					u6_printf("StartSubcribe\r\n");
					sprintf(topic,"/sys/%s/%s/thing/event/property/post_reply",PRODUCT_KEY,DEVICE_NAME);
					MQTT_SubcribPack(topic);
					//delay_ms(1000);
				}
				else if(step == 24)
				{
					u6_printf("StartSubcribe\r\n");
					sprintf(topic,"/sys/%s/%s/thing/file/download_reply",PRODUCT_KEY,DEVICE_NAME);
					MQTT_SubcribPack(topic);
					step=9;
					BootStaFlag &=~ SUB_EVENT;
					BootStaFlag |= PUSH_EVENT;
					//delay_ms(1000);
				}
				u6_printf("\r\nstep=%d\r\n",step);
}


void Init_All()
{
	IIC_Init();
	W25Q128_Init();
	while(AT24C02_Test())
	{
	 u6_printf("24C02 Check Failed!\r\n");
	 delay_ms(500);
	 u6_printf("Please Check!\r\n ");
	 delay_ms(500);
	}
	AT24C02_ReadOTAInfo(); 
	Get_Wave();
	TIM1_PWM_Init(4200,0,0);   //频率为40k的两路相位相反的PWM	
	Uart4_Init(4800);//数据采集
	Gear_GPIO_Init();
	//User_ADC_Init();//双路采集
	
}
/* ***************************** Initialization Part        *****************************
 * 初始化函数区
 * */
void Gear_GPIO_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB,ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOD,ENABLE);


	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_14|GPIO_Pin_15;		//PB14
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
	GPIO_InitStructure.GPIO_Mode=GPIO_Mode_OUT;
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;		// 默认上拉 
	GPIO_InitStructure.GPIO_OType=GPIO_OType_PP;		//推挽输出 GPIO_OType_OD
	GPIO_Init(GPIOB, &GPIO_InitStructure);
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_8;
	GPIO_Init(GPIOD, &GPIO_InitStructure);
	PBout(14) = 1;
	PBout(15) = 1;
	PDout(8) = 0;
	
}



