#ifndef __MYIIC_MOTOR_H
#define __MYIIC_MOTOR_H

#include "main.h"
#include "i2c.h"

/* AS5600 I2CµØÖ· */
#define _ams5600_Address 0x36

/* AS5600¼Ä´æÆ÷µØÖ· */
#define _zmco 0x00
#define _zpos_hi 0x01
#define _zpos_lo 0x02
#define _mpos_hi 0x03
#define _mpos_lo 0x04
#define _mang_hi 0x05
#define _mang_lo 0x06
#define _conf_hi 0x07
#define _conf_lo 0x08
#define _raw_ang_hi 0x0C
#define _raw_ang_lo 0x0D
#define _ang_hi 0x0E
#define _ang_lo 0x0F
#define _stat 0x0B
#define _agc 0x1A
#define _mag_hi 0x1B
#define _mag_lo 0x1C
#define _burn 0xFF

#define _constrain(amt,low,high) ((amt)<(low)?(low):((amt)>(high)?(high):(amt)))

/* º¯ÊýÉùÃ÷ */
uint8_t AS5600_ReadOneByte(uint8_t reg_addr);
uint16_t AS5600_ReadTwoBytes(uint8_t reg_addr_hi, uint8_t reg_addr_lo);
void AS5600_WriteOneByte(uint8_t reg_addr, uint8_t data);
void AS5600_WriteTwoBytes(uint8_t reg_addr_hi, uint8_t reg_addr_lo, uint16_t data);

int16_t AS5600_getRawAngle2(void);
float AS5600_GetAngle(void);

uint8_t AS5600_ReadOneByte2(uint8_t reg_addr);
uint16_t AS5600_ReadTwoBytes2(uint8_t reg_addr_hi, uint8_t reg_addr_lo);
void AS5600_WriteOneByte2(uint8_t reg_addr, uint8_t data);
void AS5600_WriteTwoBytes2(uint8_t reg_addr_hi, uint8_t reg_addr_lo, uint16_t data);

int16_t AS5600_getRawAngle(void);
float AS5600_GetAngle2(void);

void AS5600_Speed_Init_I2C(void);
void AS5600_Speed_Init_I2C2(void);

float AS5600_GetSpeed(void);
float AS5600_GetSpeed_RPM_I2C_Precise2(void);

void AS5600_Update(void);

float AS5600_GetAngle(void);
float AS5600_GetAngle2(void);

float AS5600_GetVelocity(void);
float AS5600_GetSpeed(void);

float AS5600_GetSpeed2(void);

float AS5600_angle_difference(float a, float b);
	
//void AS5600_zero_electric_angle_calibration(SVPWM_T *svpwm_t,int pole_pair);

#endif
