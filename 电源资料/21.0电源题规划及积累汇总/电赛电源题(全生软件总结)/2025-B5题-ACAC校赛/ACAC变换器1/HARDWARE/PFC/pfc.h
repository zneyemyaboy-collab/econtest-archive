#ifndef __PFC_H
#define __PFC_H

#include "sys.h"
#include "math.h"
#include "arm_math.h"

#define M_PI 3.1415926

#define FSW 20e3

#define ssrf_ts 1 / FSW
#define ssrf_kp 1.007f
#define sser_ki 0.006f
#define ssrf_up_limt 63
#define ssrf_low_limt 43
#define value_2pi 2.0f * 3.1415926

//[0.003405429629029,0,-0.003405429629029]
//[0.010982881827120,0,-0.010982881827120]
#define SIGO_U_GAIN 1
#define SIGO_U_B0 0.010982881827120
#define SIGO_U_B1 0
#define SIGO_U_B2 -0.010982881827120

//[1,-1.993165860418354,0.993189140741942]
//[1,-1.977790221205283,0.978034236345759]
#define SIGO_U_A1 -1.977790221205283
#define SIGO_U_A2 0.978034236345759

// qu coeff [8.229594388365577e-06,1.645918877673115e-05,8.229594388365577e-06]
//[8.625935215831610e-05,1.725187043166322e-04,8.625935215831610e-05]
#define SIGO_QU_GAIN 1.0e-03
#define SIGO_QU_B0 0.08625935215831610
#define SIGO_QU_B1 0.1725187043166322
#define SIGO_QU_B2 0.08625935215831610

// q coef  [1,-1.993165860418354,0.993189140741942]
//[1,-1.977790221205283,0.978034236345759]
#define SIGO_QU_A1 -1.977790221205283
#define SIGO_QU_A2 0.978034236345759
//
// Const data define
//
typedef struct DIS_2ORDER_TF_COEF_TAG
{
    float gain;
    float B0;
    float B1;
    float B2;
    float A1;
    float A2;
} DIS_2ORDER_TF_COEF_DEF;

typedef struct DIS_2ORDER_TF_DATA_TAG
{
    float output;
    float w0;
    float w1;
    float w2;
} DIS_2ORDER_TF_DATA_DEF;

//
// SOGI PLL date struct
//
typedef struct SOGI_PLL_DATA_STRUCT_TAG
{
    float ac_u;
    float ac_qu;
    float u_q;
    float u_d;
    float theta;
    float theta_1;
    float cos_theta;
    float sin_theta;
    float grid_freq;
    float pll_freq_out;
    float delta_t;

    DIS_2ORDER_TF_COEF_DEF sogi_u_coeff;
    DIS_2ORDER_TF_DATA_DEF sogi_u_data;

    DIS_2ORDER_TF_COEF_DEF sogi_qu_coeff;
    DIS_2ORDER_TF_DATA_DEF sogi_qu_data;

    float spll_kp;
    float spll_ki;
    float spll_integrator;
    float spll_freq_min_limt;
    float spp_freq_max_limt;
		
} SOGI_PLL_DATA_DEF;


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

void sogi_pll_init(SOGI_PLL_DATA_DEF *spll_obj, float grid_freq, float ts);
float discrete_2order_tf(const float input, DIS_2ORDER_TF_COEF_DEF *coeff, DIS_2ORDER_TF_DATA_DEF *data);
void spll_sogi_func(SOGI_PLL_DATA_DEF *spll_obj, float grid_volt_sen);
void spll_sogi_PF(SOGI_PLL_DATA_DEF *spll_obj, float grid_volt_sen, float PF,uint8_t mode);
float cac_rms(float x);
float cac_rms_Io(float x);
float cac_rms_Io1(float x);
#endif
