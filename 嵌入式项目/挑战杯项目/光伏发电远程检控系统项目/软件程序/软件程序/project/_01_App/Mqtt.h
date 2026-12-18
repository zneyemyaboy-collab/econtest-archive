#ifndef __MQTT_H
#define __MQTT_H

#include "User_header.h"
#include "stdint.h"

#define CLIENTID    "REPLACE_LOCALLY"
#define USERNAME    "REPLACE_LOCALLY"
#define PASSWORD    "REPLACE_LOCALLY"

typedef struct{
	uint8_t   Pack_buff[512];
	uint16_t  MessageID;
	uint16_t  Fixed_len;
	uint16_t  Variable_len;
	uint16_t  Payload_len;
	uint16_t  Remaining_len;
	
	uint8_t   CMD_buff[512];
	int streamId;
	int counter;                  //OTA总共下载次数
	int num;                      //OTA当前下载的次数
	int downlen;                  //OTA当前要下载的字节

	
}MQTT_CB;


extern u16 U3SendDatalen;
extern u8 *U3SendDataBuf;
extern u16 U3RecDatalen;
extern MQTT_CB  Aliyun_mqtt;


void MQTT_DealPublishData(uint8_t *data, uint16_t data_len);
void MQTT_ConnectPack(void);
void MQTT_SubcribPack(char *topic);
void MQTT_PublishDataQs0(char *topic, char *data);
void MQTT_PublishDataQs1(char *topic, char *data);
u16 CpInteger(u16 n);
#endif



