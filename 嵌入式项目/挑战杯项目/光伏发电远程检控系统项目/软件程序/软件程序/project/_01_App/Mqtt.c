#include "Mqtt.h"

MQTT_CB  Aliyun_mqtt;
u16 U3SendDatalen;
u8 *U3SendDataBuf;
u16 U3RecDatalen;

void MQTT_DealPublishData(uint8_t *data, uint16_t data_len)
{
	uint8_t i;
	
	for(i=1;i<5;i++){            //最多循环4次，判断剩余长度占用几个字节
		if((data[i]&0x80)==0)    //如果BIT7不是1，进入if
			break;               //退出for循环，此时i的值就是剩余长度占用的字节数
	}
	
	memset(Aliyun_mqtt.CMD_buff,0,512);                          //清空缓冲区
	memcpy(Aliyun_mqtt.CMD_buff,&data[1+i+2],data_len-1-i-2);    //拷贝数据到缓冲区
}
void MQTT_ConnectPack(void)
{
	Aliyun_mqtt.MessageID = 1;
	Aliyun_mqtt.Fixed_len = 1;//剩余长度字段
	Aliyun_mqtt.Variable_len = 10;//可变报头的长度
	Aliyun_mqtt.Payload_len = 2 + strlen(CLIENTID) + 2 + strlen(USERNAME) + 2 + strlen(PASSWORD);//上有效载荷的长度
	Aliyun_mqtt.Remaining_len = Aliyun_mqtt.Variable_len + Aliyun_mqtt.Payload_len;//剩余价值长度
	
	Aliyun_mqtt.Pack_buff[0] = 0x10;//固定
	do{
		if(Aliyun_mqtt.Remaining_len/128 == 0){
			Aliyun_mqtt.Pack_buff[Aliyun_mqtt.Fixed_len] = Aliyun_mqtt.Remaining_len; 
		}else{
			Aliyun_mqtt.Pack_buff[Aliyun_mqtt.Fixed_len] = (Aliyun_mqtt.Remaining_len%128)|0x80;
		}
		Aliyun_mqtt.Fixed_len++;
		Aliyun_mqtt.Remaining_len = Aliyun_mqtt.Remaining_len/128;
	}while(Aliyun_mqtt.Remaining_len);//剩余长度值
	
	Aliyun_mqtt.Pack_buff[Aliyun_mqtt.Fixed_len+0] = 0x00;
	Aliyun_mqtt.Pack_buff[Aliyun_mqtt.Fixed_len+1] = 0x04;//固定
	Aliyun_mqtt.Pack_buff[Aliyun_mqtt.Fixed_len+2] = 0x4D;
	Aliyun_mqtt.Pack_buff[Aliyun_mqtt.Fixed_len+3] = 0x51;
	Aliyun_mqtt.Pack_buff[Aliyun_mqtt.Fixed_len+4] = 0x54;
	Aliyun_mqtt.Pack_buff[Aliyun_mqtt.Fixed_len+5] = 0x54;
	Aliyun_mqtt.Pack_buff[Aliyun_mqtt.Fixed_len+6] = 0x04;//协议级别 04
	Aliyun_mqtt.Pack_buff[Aliyun_mqtt.Fixed_len+7] = 0xC2;//1100 0010连接标志
	Aliyun_mqtt.Pack_buff[Aliyun_mqtt.Fixed_len+8] = 0x00;//保活值为100s
	Aliyun_mqtt.Pack_buff[Aliyun_mqtt.Fixed_len+9] = 0x64;
	
	Aliyun_mqtt.Pack_buff[Aliyun_mqtt.Fixed_len+10] = strlen(CLIENTID)/256;
	Aliyun_mqtt.Pack_buff[Aliyun_mqtt.Fixed_len+11] = strlen(CLIENTID)%256;
	memcpy(&Aliyun_mqtt.Pack_buff[Aliyun_mqtt.Fixed_len+12],CLIENTID,strlen(CLIENTID));
	
	Aliyun_mqtt.Pack_buff[Aliyun_mqtt.Fixed_len+12+strlen(CLIENTID)] = strlen(USERNAME)/256;
	Aliyun_mqtt.Pack_buff[Aliyun_mqtt.Fixed_len+13+strlen(CLIENTID)] = strlen(USERNAME)%256;
	memcpy(&Aliyun_mqtt.Pack_buff[Aliyun_mqtt.Fixed_len+14+strlen(CLIENTID)],USERNAME,strlen(USERNAME));
	
	Aliyun_mqtt.Pack_buff[Aliyun_mqtt.Fixed_len+14+strlen(CLIENTID)+strlen(USERNAME)] = strlen(PASSWORD)/256;
	Aliyun_mqtt.Pack_buff[Aliyun_mqtt.Fixed_len+15+strlen(CLIENTID)+strlen(USERNAME)] = strlen(PASSWORD)%256;
	memcpy(&Aliyun_mqtt.Pack_buff[Aliyun_mqtt.Fixed_len+16+strlen(CLIENTID)+strlen(USERNAME)],PASSWORD,strlen(PASSWORD));
	
	U3SendDatalen = Aliyun_mqtt.Fixed_len + Aliyun_mqtt.Variable_len + Aliyun_mqtt.Payload_len;
	U3SendDataBuf = Aliyun_mqtt.Pack_buff;
	U3RecDatalen = 17+CpInteger(U3SendDatalen);
	u3_printf("AT+CIPSEND=%d\r\n",U3SendDatalen);//发送数据长度
		//U3RecDatalen = 17+U3SendDatalen;
	//USART3_SendData(Aliyun_mqtt.Fixed_len + Aliyun_mqtt.Variable_len + Aliyun_mqtt.Payload_len,Aliyun_mqtt.Pack_buff);
	
//	for(i=0;i<(Aliyun_mqtt.Fixed_len + Aliyun_mqtt.Variable_len + Aliyun_mqtt.Payload_len);i++){        //根据U0_TxBuff缓冲区数据量，一个字节一个字节的循环发送
//		while(USART_GetFlagStatus(USART3,USART_FLAG_TXE)!=1);  //等待发送寄存器空
//		USART_SendData(USART3,Aliyun_mqtt.Pack_buff[i]);         //填入数据
//	}
//	while(USART_GetFlagStatus(USART3,USART_FLAG_TC)!=1); 

	//u3_printf("len = %d\r\n ",Aliyun_mqtt.Fixed_len + Aliyun_mqtt.Variable_len + Aliyun_mqtt.Payload_len);
//	for(i=0;i<(Aliyun_mqtt.Fixed_len + Aliyun_mqtt.Variable_len + Aliyun_mqtt.Payload_len);i++){
//		u3_printf("%02x",Aliyun_mqtt.Pack_buff[i]);
//	}
}
/*-------------------------------------------------*/
/*函数名：构建MQTT协议Subcrib报文                  */
/*参  数：topic：需要订阅的主题Topic               */
/*返回值：无                                       */
/*-------------------------------------------------*/
void MQTT_SubcribPack(char *topic)
{
	
	Aliyun_mqtt.Fixed_len = 1;   //剩余长度字段                                                          
	Aliyun_mqtt.Variable_len = 2; //可变报头长度，2
	Aliyun_mqtt.Payload_len = 2 + strlen(topic) + 1; // 有效载荷的长度   长度+topic+服务质量要求（阿里只有0）                                   
	Aliyun_mqtt.Remaining_len = Aliyun_mqtt.Variable_len + Aliyun_mqtt.Payload_len;        //计算剩余长度
	
	Aliyun_mqtt.Pack_buff[0] = 0x82;    //固定报头                                                             //Subcrib报文固定报头第1个字节，0x82
	do{                                                                                  
		if(Aliyun_mqtt.Remaining_len/128 == 0){                                                      //判断剩余长度是否够128，如果不够，进入if
			Aliyun_mqtt.Pack_buff[Aliyun_mqtt.Fixed_len] = Aliyun_mqtt.Remaining_len;                //记录数值
		}else{                                                                                       //判断剩余长度是否够128，如果够，进入else，需要向前进一个字节
			Aliyun_mqtt.Pack_buff[Aliyun_mqtt.Fixed_len] = (Aliyun_mqtt.Remaining_len%128)|0x80;     //记录数值，并置位BIT7，表示需要向前进一个字节
		}
		Aliyun_mqtt.Fixed_len++;                                                                     //固定报头长度+1
		Aliyun_mqtt.Remaining_len = Aliyun_mqtt.Remaining_len/128;                                   //取整128
	}while(Aliyun_mqtt.Remaining_len); //存放剩余价值长度                                                              //如果不是0，则再一次循环，如果是0就退出
	
	Aliyun_mqtt.Pack_buff[Aliyun_mqtt.Fixed_len+0] = Aliyun_mqtt.MessageID/256;     //可变报头，报文标识符高字节
	Aliyun_mqtt.Pack_buff[Aliyun_mqtt.Fixed_len+1] = Aliyun_mqtt.MessageID%256;     //可变报头，报文标识符低字节
	Aliyun_mqtt.MessageID++;                                                        //报文标识符变量+1

	Aliyun_mqtt.Pack_buff[Aliyun_mqtt.Fixed_len+2] = strlen(topic)/256;	            //负载，订阅的Topic字符串长度表示高字节
	Aliyun_mqtt.Pack_buff[Aliyun_mqtt.Fixed_len+3] = strlen(topic)%256;	            //负载，订阅的Topic字符串长度表示低字节
	memcpy(&Aliyun_mqtt.Pack_buff[Aliyun_mqtt.Fixed_len+4],topic,strlen(topic));    //负载，拷贝订阅的Topic字符串
	
	Aliyun_mqtt.Pack_buff[Aliyun_mqtt.Fixed_len+4+strlen(topic)] = 0;               //负载，订阅的Topic服务质量等级

	U3SendDatalen = Aliyun_mqtt.Fixed_len + Aliyun_mqtt.Variable_len + Aliyun_mqtt.Payload_len;
	U3SendDataBuf = Aliyun_mqtt.Pack_buff;
	U3RecDatalen = 17+CpInteger(U3SendDatalen);//AT+CIPSEND=%d\r\n的长度
	u3_printf("AT+CIPSEND=%d\r\n",U3SendDatalen);//发送数据长度
//	u6_printf("CIP=%d\r\n",U3RecDatalen);
//	u6_printf("len = %d\r\n ",Aliyun_mqtt.Fixed_len + Aliyun_mqtt.Variable_len + Aliyun_mqtt.Payload_len);
//	for(i=0;i<(Aliyun_mqtt.Fixed_len + Aliyun_mqtt.Variable_len + Aliyun_mqtt.Payload_len);i++){
//		u6_printf("%02x ",Aliyun_mqtt.Pack_buff[i]);
//	}
}

/*-------------------------------------------------*/
/*函数名：向服务器发送等级0的Publish报文           */
/*参  数：topic：需要发送数据的Topic               */
/*参  数：data：数据                               */
/*返回值：无                                       */
/*-------------------------------------------------*/
void MQTT_PublishDataQs0(char *topic, char *data)
{
	Aliyun_mqtt.Fixed_len = 1;                                                           //固定报头长度，暂定1
	Aliyun_mqtt.Variable_len = 2 + strlen(topic);                                        //计算可变报头长度
	Aliyun_mqtt.Payload_len = strlen(data);                                              //计算负载长度
	Aliyun_mqtt.Remaining_len = Aliyun_mqtt.Variable_len + Aliyun_mqtt.Payload_len;      //计算剩余长度长度
	
	Aliyun_mqtt.Pack_buff[0] = 0x30;                                                                 //等级0的Publish报文固定报头第1个字节，0x30
	do{                                                                                  
		if(Aliyun_mqtt.Remaining_len/128 == 0){                                                      //判断剩余长度是否够128，如果不够，进入if
			Aliyun_mqtt.Pack_buff[Aliyun_mqtt.Fixed_len] = Aliyun_mqtt.Remaining_len;                //记录数值
		}else{                                                                                       //判断剩余长度是否够128，如果够，进入else，需要向前进一个字节
			Aliyun_mqtt.Pack_buff[Aliyun_mqtt.Fixed_len] = (Aliyun_mqtt.Remaining_len%128)|0x80;     //记录数值，并置位BIT7，表示需要向前进一个字节
		}
		Aliyun_mqtt.Fixed_len++;                                                                     //固定报头长度+1
		Aliyun_mqtt.Remaining_len = Aliyun_mqtt.Remaining_len/128;                                   //取整128
	}while(Aliyun_mqtt.Remaining_len);                                                               //如果不是0，则再一次循环，如果是0就退出	
	
	Aliyun_mqtt.Pack_buff[Aliyun_mqtt.Fixed_len+0] = strlen(topic)/256;                              //可变报头，发送数据的Topic字符串长度表示高字节    
	Aliyun_mqtt.Pack_buff[Aliyun_mqtt.Fixed_len+1] = strlen(topic)%256;                              //可变报头，发送数据的Topic字符串长度表示低字节
	memcpy(&Aliyun_mqtt.Pack_buff[Aliyun_mqtt.Fixed_len+2],topic,strlen(topic));                     //可变报头，拷贝发送数据的Topic字符串
	memcpy(&Aliyun_mqtt.Pack_buff[Aliyun_mqtt.Fixed_len+2+strlen(topic)],data,strlen(data));         //负载，拷贝发送的数据
	
	U3SendDatalen = Aliyun_mqtt.Fixed_len + Aliyun_mqtt.Variable_len + Aliyun_mqtt.Payload_len;
	U3SendDataBuf = Aliyun_mqtt.Pack_buff;
	U3RecDatalen = 17+CpInteger(U3SendDatalen);
	u3_printf("AT+CIPSEND=%d\r\n",U3SendDatalen);

}

void MQTT_PublishDataQs1(char *topic, char *data)
{
	Aliyun_mqtt.Fixed_len = 1;                                                           //固定报头长度，暂定1
	Aliyun_mqtt.Variable_len = 2 + 2 + strlen(topic);                                    //计算可变报头长度
	Aliyun_mqtt.Payload_len = strlen(data);                                              //计算负载长度
	Aliyun_mqtt.Remaining_len = Aliyun_mqtt.Variable_len + Aliyun_mqtt.Payload_len;      //计算剩余长度长度
	
	Aliyun_mqtt.Pack_buff[0] = 0x32;                                                                 //等级1的Publish报文固定报头第1个字节，0x32
	do{                                                                                  
		if(Aliyun_mqtt.Remaining_len/128 == 0){                                                      //判断剩余长度是否够128，如果不够，进入if
			Aliyun_mqtt.Pack_buff[Aliyun_mqtt.Fixed_len] = Aliyun_mqtt.Remaining_len;                //记录数值
		}else{                                                                                       //判断剩余长度是否够128，如果够，进入else，需要向前进一个字节
			Aliyun_mqtt.Pack_buff[Aliyun_mqtt.Fixed_len] = (Aliyun_mqtt.Remaining_len%128)|0x80;     //记录数值，并置位BIT7，表示需要向前进一个字节
		}
		Aliyun_mqtt.Fixed_len++;                                                                     //固定报头长度+1
		Aliyun_mqtt.Remaining_len = Aliyun_mqtt.Remaining_len/128;                                   //取整128
	}while(Aliyun_mqtt.Remaining_len);                                                               //如果不是0，则再一次循环，如果是0就退出	
	
	Aliyun_mqtt.Pack_buff[Aliyun_mqtt.Fixed_len+0] = strlen(topic)/256;     //可变报头，发送数据的Topic字符串长度表示高字节
	Aliyun_mqtt.Pack_buff[Aliyun_mqtt.Fixed_len+1] = strlen(topic)%256;      //可变报头，发送数据的Topic字符串长度表示低字节
	memcpy(&Aliyun_mqtt.Pack_buff[Aliyun_mqtt.Fixed_len+2],topic,strlen(topic));//可变报头，拷贝发送数据的Topic字符串
	
	Aliyun_mqtt.Pack_buff[Aliyun_mqtt.Fixed_len+2+strlen(topic)] = Aliyun_mqtt.MessageID/256;        //可变报头，报文标识符高字节
	Aliyun_mqtt.Pack_buff[Aliyun_mqtt.Fixed_len+3+strlen(topic)] = Aliyun_mqtt.MessageID%256;        //可变报头，报文标识符低字节
	Aliyun_mqtt.MessageID++;                                                                         //报文标识符变量+1
	
	memcpy(&Aliyun_mqtt.Pack_buff[Aliyun_mqtt.Fixed_len+4+strlen(topic)],data,strlen(data));         //负载，拷贝发送的数据
	
	U3SendDatalen = Aliyun_mqtt.Fixed_len + Aliyun_mqtt.Variable_len + Aliyun_mqtt.Payload_len;
	U3SendDataBuf = Aliyun_mqtt.Pack_buff;
	U3RecDatalen = 17+CpInteger(U3SendDatalen);
	u3_printf("AT+CIPSEND=%d\r\n",U3SendDatalen);
}


u16 CpInteger(u16 n)
{
	u16 count = 0; 
	
	if(n == 0)//n为0的情况,个人感觉无位数，退出 
	{
		return 0;
	}
	else
	{
		while(n)
		{
			n=n/10;//每次去掉数字最后一位
			count++;//循环一次计数器+1
		}
	}
	return count;
}
