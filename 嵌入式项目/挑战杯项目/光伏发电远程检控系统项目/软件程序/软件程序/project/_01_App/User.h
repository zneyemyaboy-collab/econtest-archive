/* ****************************
 * Project description:
 *
 * A Project empty template head file
 *
 * Author: 创新基地 -> 2019 Mao
 *
 * Creation Date: 2021/09/05
 *
 * Update date: 2021/11/03
 * ****************************/
#ifndef USER_H
#define USER_H

/* ***************************** Include & Define Part     	*****************************
 * 头文件声明及宏定义区
 * */
#include "User_header.h"
#include "stdint.h"

#define  STM32_FLASH_SADDR   0x08000000         //ADDR_FLASH_SECTOR_0         //FLASH起始地址
#define  STM32_B_PAGE_SIZE   16 								//16k
#define  STM32_A_PAGE_SIZE   64           			//FLASH扇区大小,实际有64k,
#define  STM32_B_PAGE_NUM     4                	//B区扇区个数 4*16 = 64k   
#define  STM32_A_PAGE_NUM     1                       //A区扇区个数
#define  STM32_A_START_PAGE  STM32_B_PAGE_NUM      //A区起始扇区编号
#define  STM32_A_SADDR       0x08010000  //A区起始地址  ADDR_FLASH_SECTOR_5

#define  UPDATA_A_FLAG      0x00000001        //状态标志位，置位表明需要更新A了
#define  IAP_XMODEMC_FLAG   0x00000002        //状态标志位，置位表明Xmdoem协议第一阶段发送大写C       
#define  IAP_XMODEMD_FLAG   0x00000004        //状态标志位，置位表明Xmdoem协议第二阶段处理数据包     
#define  SET_VERSION_FLAG   0x00000008        //状态标志位，置位表明需要设置OTA版本号
#define  CMD_5_FLAG         0x00000010        //状态标志位，置位表明需要处理命令5
#define  CMD5_XMODEM_FLAG   0x00000020        //状态标志位，置位表明需要利用Xmdoem协议处理命令5的操作，把程序数据写到W25Q64相应的块中
#define  CMD_6_FLAG         0x00000040        //状态标志位，置位表明需要处理命令6


#define  CONNECT_OK					0x00000100  			//连接tcp成功
#define  OTA_EVENT					0x00000200				//下载升级包事件
#define  SUB_EVENT					0x00000400				
#define  PUSH_EVENT					0x00000800				
#define  TCP_EVENT					0x00001000				//连接服务器阶段
#define  Int_OK							0x00002000				//连接服务器阶段

#define OTA_SET_FLAG        0xAABB1122        //OTA_flag对勾状态对应的数值，如果OTA_flag等于该值，说明需要OTA更新A区

//#define PI 3.1415926
typedef struct{          
	uint32_t OTA_flag;                        //标志性的变量，等于OTA_SET_FLAG定义的值时，表明需要OTA更新A区
	uint32_t Firelen[11];                     //W25Q64中不同块中程序固件的长度，0号成员固定对应W25Q64中编码0的块，用于OTA
	uint8_t  OTA_ver[32];
}OTA_InfoCB;                                  //OTA相关的信息结构体，需要保存到24C02
#define OTA_INFOCB_SIZE sizeof(OTA_InfoCB)    //OTA相关的信息结构体占用的字节长度
	
typedef struct{
	uint8_t  Updatabuff[1024];      //更新A区时，用于保存从W25Q64中读取的数据
	uint32_t W25Q64_BlockNB;                  //用于记录从哪个W25Q64的块中读取数据
	uint32_t XmodemTimer;                     //用于记录Xmdoem协议第一阶段发送大写C 的时间间隔                   
	uint32_t XmodemNB;                        //用于记录Xmdoem协议接收到多少数据包了
	uint32_t XmodemCRC;	                      //用于保存Xmdoem协议包计算的CRC16校验值
}UpDataA_CB;                                  

extern OTA_InfoCB OTA_Info;   //外部变量声明
extern UpDataA_CB UpDataA;    //外部变量声明
extern uint32_t BootStaFlag;  //外部变量声明
extern u32 ota_cnt;
extern u8 DataState; 
//extern uint16_t datalen;

/* ***************************** Function Declaration Part  *****************************
 * 函数声明区
 * */
void User_main(void);
void Subcribe_All(void);
void Get_ALL_Data(void);
void Init_All(void);
void Data_Processing(void);
void Gear_GPIO_Init(void);
/* ***************************** Variable definition Part   *****************************/







#endif






