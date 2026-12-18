#include "4G.h"

int step = 0;
void U2_Event(uint8_t *data, uint16_t datalen)
{		
		Tcp_4G_Link(data,datalen);//联网过程
		if((datalen == 6)&&data[0]== 0x20)   
		{		
				u6_printf("\r\n收到CONNACK报文\r\n");	                                       //串口发送数据
				if(data[3]==0x00)
					{   
						BootStaFlag &=~ TCP_EVENT;
            BootStaFlag |= CONNECT_OK;
						u6_printf("CONNECT报文成功连接服务器\r\n");                            //串口发送数据
						BootStaFlag |=SUB_EVENT;
						step = 20;//准备发送Subcribe
																															//上传当前版本号
					}                 	
		}
		else if(((datalen == 7)&&(data[0]==0x90)||(datalen>60&&datalen<100)&&(data[datalen-7]==0x90))&&step >=20)
		{                          
				u6_printf("\r\n收到SUBACK报文\r\n");	                     
				if((data[datalen-3]==0x00)||(data[datalen-3]==0x01))
				{     
					u6_printf("SUBCRIBE订阅报文成功%d\r\n",step);
					step++;					
				}
				else
				{													  								
					u6_printf("SUBCRIBE订阅报文错误，准备重启\r\n");  
					PDout(8) = 1;
					delay_ms(1000);
					step = 0;
					Tcpcnt = 0;
					waitcnt = 0;
					BootStaFlag = TCP_EVENT;
					PDout(8) = 0;					
					//NVIC_SystemReset();                                   //重启
				}                   	
		}
		else if((BootStaFlag&CONNECT_OK)&&(data[0]==0x30))//收到等级0的PUBLISH报文
		{                      
			//u6_printf("\r\n收到等级0的PUBLISH报文\r\n"); 
			MQTT_DealPublishData(data,datalen);			
			Get_Ota_Data_Request();//获取ota信息后，进行第一次分片ota请求
			Get_Ota_Data_Reply(data,datalen);//获取分片请求的回复
			//MQTT_DealPublishData(data,datalen); 
		}
		
}

int waitcnt = 0;
void Tcp_4G_Link(uint8_t *data, uint16_t datalen)
{
	waitcnt = (waitcnt+1)%2000;
	if((datalen == 33)&&((memcmp(data,"\r\n+NITZ",6) == 0)||(memcmp(data,"\r\n*CGE",6) == 0))){      
			
		u6_printf("\r\n4G模块初始化完成\r\n");//匹配波特率
		u3_printf("AT\r\n");
		step = 1;
		waitcnt = 0;
	}
	else if((datalen == 10)&&(memcmp(data,"AT\r\n\r\nOK\r\n",10) == 0))
	{
		u6_printf("\r\n卡已插好\r\n");
		u3_printf("AT+CREG?\r\n");//查询网络注册状态
		step = 3;
		waitcnt = 0;
	}
	else if((datalen == 30)&&(memcmp(data,"AT+CREG?\r\n\r\n+CREG: 0,1\r\n\r\nOK\r\n",30) == 0))
	{
		u6_printf("\r\n网络注册状态成功\r\n");
		u3_printf("AT+CIPMODE=0\r\n");//设置为非透明传输
		step = 4;
		waitcnt = 0;
	}
	else if((datalen == 20)&&(memcmp(data,"\r\n+CREG: 0,1\r\n\r\nOK\r\n",20) == 0))
	{
		u6_printf("\r\n网络注册状态成功\r\n");
		u3_printf("AT+CIPMODE=0\r\n");//设置为非透明传输
		step = 4;
		waitcnt = 0;
	}
	else if((datalen == 20)&&(memcmp(data,"AT+CIPMODE=0\r\n\r\nOK\r\n",20) == 0))
	{
		u6_printf("\r\n设置为非透明传输成功\r\n");
		u3_printf("AT+CIPMUX=0\r\n");//设置IP为单链接
		step = 5;
		waitcnt = 0;
	}
	else if((datalen == 19)&&(memcmp(data,"AT+CIPMUX=0\r\n\r\nOK\r\n",19) == 0))
	{
		u6_printf("\r\n设置IP为单链接成功\r\n");
		u3_printf("AT+CIPSTART=%s,%s,%d\r\n","TCP",mqttHostUrl,mqttport);
		step = 6;
		waitcnt = 0;
	}
	else if((datalen == 43+strlen(mqttHostUrl))&&(memcmp(data+43+strlen(mqttHostUrl)-12,"CONNECT OK\r\n",12) == 0))
	{
		u6_printf("\r\nTCP连接成功\r\n",Datalen2);
		u3_printf("AT+CIPQSEND=1\r\n");//非透传发送数据发送模式-快模式
		BootStaFlag |= Int_OK;//成功连上TCP
		step = 7;
		waitcnt = 0;
	}
	else if((datalen == 14)&&(memcmp(data,"\r\nCONNECT OK\r\n",12) == 0))
	{
		u6_printf("\r\nTCP连接成功\r\n",Datalen2);
		u3_printf("AT+CIPQSEND=1\r\n");//非透传发送数据发送模式-快模式
		BootStaFlag |= Int_OK;//成功连上TCP
		step = 7;
		waitcnt = 0;
	}
	
	
	#if 0
	//设置心跳包
	else if((datalen == 87)&&(memcmp(data+87-12,"CONNECT OK\r\n",12) == 0))
	{
		u6_printf("\r\nTCP连接成功\r\n");
		u3_printf("AT^HEARTCONFIG=1,0,30\r\n");//设置心跳包参数
		step = 7;
		waitcnt = 0;
	}
	else if((datalen == 23)&&(memcmp(data,"AT^HEARTCONFIG=1,0,30\r\n\r\n",23) == 0))
	{
		u6_printf("\r\n设置心跳包参数成功\r\n");
		u3_printf("AT^HEARTBEAT=0,C000\r\n");//设置心跳包内容
		step = 7;
		waitcnt = 0;
	}
	else if((datalen == 29)&&(memcmp(data,"AT^HEARTCONFIG=1,0,30\r\n\r\nOK\r\n",29) == 0))
	{
		u6_printf("\r\n设置心跳包参数成功\r\n");
		u3_printf("AT^HEARTBEAT=0,C000\r\n");//设置心跳包内容
		step = 7;
		waitcnt = 0;
	}
	else if((datalen == 27)&&(memcmp(data,"AT^HEARTBEAT=0,C000\r\n\r\nOK\r\n",27) == 0))
	{
		u6_printf("\r\n设置心跳包内容成功\r\n");
		u3_printf("AT+CIPQSEND=1\r\n");//非透传发送数据发送模式-快模式
		step = 7;
		waitcnt = 0;
	}
	#endif
	else if((datalen == 21)&&(memcmp(data,"AT+CIPQSEND=1\r\n\r\nOK\r\n",21) == 0))
	{
		u6_printf("\r\n设置非透传发送数据发送模式-快模式成功\r\n");
		step = 8; 
		Tcpcnt= 0;
		MQTT_ConnectPack();//连接设备
		waitcnt = 0;
	}
	else if((datalen == U3RecDatalen)&&(memcmp(data+U3RecDatalen-2,">",1) == 0))
	{	
		//USART3_SendData(U3SendDatalen,U3SendDataBuf);
		//u6_printf("\r\n发送数据长度完成\r\n");
		u3_sdata(U3SendDataBuf,U3SendDatalen);
    U3SendDatalen = 0;		
		waitcnt = 0;
	}

	#if 1
	if(waitcnt!=0&&(BootStaFlag&TCP_EVENT))
	{
		delay_ms(10);
			switch (step)
			{
				case 0:break;
				case 1:u3_printf("AT\r\n");break;
//				case 2:u3_printf("AT+CPIN?\r\n");//查询卡是否插好
//				case 3:u3_printf("AT+CREG?\r\n");break;//查询网络注册状态
//				case 4:u3_printf("AT+CIPMODE=0\r\n");break;//设置为非透明传输
//				case 5:u3_printf("AT+CIPMUX=0\r\n");break;//设置IP为单链接
//				case 6:u3_printf("AT+CIPSTART=%s,%s,%d\r\n","TCP",mqttHostUrl,mqttport);break;//TCP连接
//				case 7:u3_printf("AT+CIPQSEND=1\r\n");break;//设置非透传发送数据发送模式-快模式
//				case 8:break;//发connect
//				default :NVIC_SystemReset();
			}			
	}

	#endif
	//waitcnt++;
}




void 	Get_Ota_Data_Request(void)//获取ota信息后，进行第一次分片ota请求
{
	char topic[100];
	
	sprintf(topic,"/ota/device/upgrade/%s/%s",PRODUCT_KEY,DEVICE_NAME);//大小，id，版号
	if(strstr((char *)Aliyun_mqtt.CMD_buff,topic))
	{
		//按格式提取关键数据成功，进入if
		if(sscanf((char *)Aliyun_mqtt.CMD_buff+strlen(topic),"{\"code\":\"1000\",\"data\":{\"size\":%d,\"streamId\":%d,\"sign\":\"%*32s\",\"dProtocol\":\"mqtt\",\"version\":\"%26s\",\"signMethod\":\"Md5\",\"streamFileId\":1,\"md5\":\"%*32s\"},\"id\":%*d,\"message\":\"success\"}",&OTA_Info.Firelen[0],&Aliyun_mqtt.streamId,OTA_Info.OTA_ver)==3)//大小，id，版号
				{
				u6_printf("OTA固件大小：%d\r\n",OTA_Info.Firelen[0]);             //串口发送数据
				u6_printf("OTA固件ID：%d\r\n",Aliyun_mqtt.streamId);           //串口发送数据
				u6_printf("OTA固件版本号：%s\r\n",OTA_Info.OTA_ver);    //串口发送数据
				BootStaFlag |= OTA_EVENT; //下载升级包事件
				W25Q128_Erase_Block(0);                                            //清除0号块数据
				if(OTA_Info.Firelen[0]%256==0){                                   //判断固件大小是否是256的整数倍，是的话进入if
					Aliyun_mqtt.counter = OTA_Info.Firelen[0]/256;                //每次下载256字节，计算下载次数
				}else{                                                         //判断固件大小是否是256的整数倍，不是的话进入else
					Aliyun_mqtt.counter = OTA_Info.Firelen[0]/256 + 1;            //每次下载256字节，计算下载次数
				}
				Aliyun_mqtt.num = 1;                                           //当前第1次下载
				Aliyun_mqtt.downlen = 256;                                     //记录本次下载量
				OTA_Download_Request(Aliyun_mqtt.downlen,(Aliyun_mqtt.num - 1)*256);   //发送下载数据
			}else{                                                             //按格式提取关键数据失败，进入else
				u6_printf("提取OTA下载命令错误\r\n");                          //串口发送数据
			}
		}
}
void 	Get_Ota_Data_Reply(uint8_t *data, uint16_t datalen)
{
		char topic[100];
		char temp[256];
		u16 i;
		sprintf(topic,"/sys/%s/%s/thing/file/download_reply",PRODUCT_KEY,DEVICE_NAME);//大小，id，版号
		if(strstr((char *)Aliyun_mqtt.CMD_buff,topic))
		{
			ota_cnt = 0;
			W25Q128_Write_Page(&data[datalen-Aliyun_mqtt.downlen-4],(Aliyun_mqtt.num-1)*256,256);
			Delay_ms(200);
			for(i = 0;i<256;i++)
			{	
				if(i%16==0)
					u6_printf("\r\n");
				u6_printf("%02x ",data[datalen-Aliyun_mqtt.downlen-4+i]);
			
			}			
			Delay_ms(200); 
				//W25Q64_PageWrite(&data[datalen-Aliyun_mqtt.downlen-2],Aliyun_mqtt.num-1);    //保存本次下载的256字节
			Aliyun_mqtt.num++;                                                           //当前下载次数+1
			if(Aliyun_mqtt.num<Aliyun_mqtt.counter)
				{                                     //如果小于总下载次数，进入if
					Aliyun_mqtt.downlen = 256;                                               //记录本次下载量
					OTA_Download_Request(Aliyun_mqtt.downlen,(Aliyun_mqtt.num - 1)*256);             //发送下载数据
				}
			else if(Aliyun_mqtt.num==Aliyun_mqtt.counter)
				{                              //如果等于总下载次数，进入if，说明是最后一次下载
					if(OTA_Info.Firelen[0]%256==0)
					{                                             //判断固件大小是否是256的整数倍，是的话进入if
						Aliyun_mqtt.downlen = 256;                                           //记录本次下载量
						OTA_Download_Request(Aliyun_mqtt.downlen,(Aliyun_mqtt.num - 1)*256);         //发送下载数据
					}
					else
					{                                                                   //判断固件大小是否是256的整数倍，不是的话进入else
						Aliyun_mqtt.downlen = OTA_Info.Firelen[0]%256;                          //记录本次下载量
						OTA_Download_Request(Aliyun_mqtt.downlen,(Aliyun_mqtt.num - 1)*256);         //发送下载数据	
					}
				}
			else
			 {                                                                       //如果大于总下载次数，进入else，说明下载完毕
					u6_printf("OTA下载完毕\r\n");                                            //串口发送数据
					OTA_Info.OTA_flag = OTA_SET_FLAG;                                        //设置标志位变量
					AT24C02_WriteOTAInfo();                                                   //保存到EEPROM
				 	sprintf(topic,"/ota/device/inform/%s/%s",PRODUCT_KEY,DEVICE_NAME);					//清空缓冲区
					sprintf(temp,"{\"id\": \"1\",\"params\": {\"version\": \"%s\"}}",OTA_Info.OTA_ver);  //构建数据
					//MQTT_PublishDataQs1(topic,temp); 
				  Delay_ms(1000);
					NVIC_SystemReset();                                                      //重启回B区更新
			 }
		}
}
void OTA_Download_Request(int size, int offset)
{
	char topic[100];
	char temp[256];

	sprintf(topic,"/sys/%s/%s/thing/file/download",PRODUCT_KEY,DEVICE_NAME);
	sprintf(temp,"{\"id\": \"1\",\"params\": {\"fileInfo\":{\"streamId\":%d,\"fileId\":1},\"fileBlock\":{\"size\":%d,\"offset\":%d}}}",Aliyun_mqtt.streamId,size,offset);
	u6_printf("\r\n当前第%d/%d次",Aliyun_mqtt.num,Aliyun_mqtt.counter);       //串口输出数据
	MQTT_PublishDataQs0(topic,temp);    //发送数据到服务器
	Delay_ms(300);                                                            //延时，阿里云限速，不能发太快
}
