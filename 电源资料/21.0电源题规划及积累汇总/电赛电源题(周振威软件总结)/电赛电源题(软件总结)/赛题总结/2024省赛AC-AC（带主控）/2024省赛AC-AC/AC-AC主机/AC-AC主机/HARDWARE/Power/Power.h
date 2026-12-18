#ifndef __POWER_H
#define __POWER_H	

#include "sys.h"
#include "arm_math.h"

typedef volatile struct POWER_ANALYZER 
{
    float32_t v;                //!< 输入：电压正弦信号
    float32_t i;                //!< 输入：电流信号
    float32_t sampleFreq;       //!< 输入：信号采样频率
    float32_t threshold;        //!< 输入：对应于零输入的电压水平
    float32_t vRms;             //!< 输出：RMS值
    float32_t vAvg;             //!< 输出：平均值
    float32_t vEma;             //!< 输出：指数移动平均值
    float32_t acFreq;           //!< 输出：信号频率
    float32_t acFreqAvg;        //!< 输出：信号频率平均值
    float32_t iRms;             //!< 输出：电流的RMS值
    float32_t pRms;             //!< 输出：输入功率的RMS值
    float32_t vaRms;            //!< 输出：RMS视在功率
    float32_t powerFactor;      //!< 输出：功率因数
    int16_t zcd;            //!< 输出：零交叉检测

    float32_t vSum;             //!< 内部：一个正弦周期内用于计算电压的累积和
    float32_t vSqrSum;          //!< 内部：一个正弦周期内用于计算电压平方的累积和
    float32_t iSqrSum;          //!< 内部：一个正弦周期内用于计算电流平方的累积和
    float32_t acFreqSum;        //!< 内部：信号频率的累积和
    float32_t pSum;             //!< 内部：一个正弦周期内用于计算功率的累积和
    float32_t vaSumMul;         //!< 内部：一个正弦周期内用于计算视在功率的累积和
    float32_t vNorm;            //!< 内部：输入电压的归一化值
    float32_t iNorm;            //!< 内部：输入电流的归一化值
    int16_t prevSign;       //!< 内部：用于检测零交叉的标志
    int16_t currSign;       //!< 内部：用于检测零交叉的标志
    int32_t nSamples;       //!< 内部：一个正弦周期内的样本数量
    int32_t nSamplesMin;    //!< 内部：一个正弦周期内样本数量的下限
    int32_t nSamplesMax;    //!< 内部：一个正弦周期内样本数量的上限
    float32_t inverse_nSamples; //!< 内部：一个正弦周期内样本数量的倒数
    float32_t sqrt_inverse_nSamples; //!< 内部：一个正弦周期内样本数量倒数的平方根
    int16_t slewPowerUpdate; //!< 内部：用于逐步更新功率值
    float32_t pRmsSumMul; //!< 内部：用于累积多个正弦周期内的功率值(100)
    int16_t jitterCount; //!< 内部：用于存储输入噪声引起的抖动信息
    float32_t emaFilterMultiplier; //!< 内部：用于指数移动平均滤波器的乘数值
    float32_t internum; //!< 内部：中间值，用于计算
} POWER_ANALYZER;

void POWER_ANALYZER_reset(POWER_ANALYZER *v);
void POWER_ANALYZER_config(POWER_ANALYZER *v,float32_t isrFrequency,float32_t threshold,float32_t gridMaxFreq,float32_t gridMinFreq);
void POWER_ANALYZER_run(POWER_ANALYZER *v);

#endif
