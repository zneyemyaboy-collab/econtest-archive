#ifndef __4G_H
#define __4G_H

#include "User_header.h"


#define mqttHostUrl "a1y8fX6m5Ov.iot-as-mqtt.cn-shanghai.aliyuncs.com"
#define mqttport 1883
#define PRODUCT_KEY "a1y8fX6m5Ov"
#define DEVICE_NAME "D001"
extern int step;
extern u32 Tcpcnt;
extern int waitcnt;

void U2_Event(uint8_t *data, uint16_t datalen);
int WaitOK(void);
void Tcp_4G_Link(uint8_t *data, uint16_t datalen);
void 	Get_Ota_Data_Request(void);
void 	Get_Ota_Data_Reply(uint8_t *data, uint16_t datalen);
void OTA_Download_Request(int size, int offset);
#endif

