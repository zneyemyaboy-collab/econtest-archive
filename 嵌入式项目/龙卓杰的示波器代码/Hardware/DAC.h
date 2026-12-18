#ifndef __DAC_H
#define __DAC_H	 

//定义一个关于波形的枚举类型
typedef enum
{
    SINWAVE=0,
    TRIANGLEWAE=1,
    SAWTOOTHWAVE=2,
    SQUAREWAVE=3,
    
}waveEnum;

typedef struct
{
    uint16_t data[1000];	//波形数组
    uint16_t length;//波形长度
    float vpp;//峰值
    uint32_t  hz;//频率
    waveEnum wave;//波形
    uint16_t dutycycle;//占空比
    double (*createWaveData)(uint32_t t,uint32_t T,double cycle);
}ddsStruct;

extern ddsStruct ddsStructData;

void timer4Init(uint32_t hz);
void setDDS(double vpp,uint32_t fre,double dutyCycle,waveEnum wave);
void dacClose(void);
void dacOpen(void);
void dacInit(void);
void ddsDataInit(int n);
static double ddsSinWave(uint32_t t, uint32_t T,double cycle);
static double ddsTriangleWave(uint32_t t,uint32_t T,double cycle);
static double ddsSawtoothWave(uint32_t t,uint32_t T,double cycle);
static double ddsSquareWave(uint32_t t,uint32_t T,double cycle);
void DAC1_Init(void);
void DAC1_Vol_Set(float vol);

#endif

