#include "Power.h"

// 重置电力测量模块的所有参数
void POWER_ANALYZER_reset(POWER_ANALYZER *v)
{
    v->vRms = 0;
    v->vAvg = 0;
    v->vEma = 0;
    v->acFreq = 0;
    v->iRms = 0;
    v->pRms = 0;
    v->vaRms = 0;
    v->powerFactor = 0;
    v->zcd = 0;
    v->vSum = 0;
    v->vSqrSum = 0;
    v->iSqrSum = 0;
    v->pSum = 0;
    v->vaSumMul = 0;
    v->vNorm = 0;
    v->iNorm = 0;
    v->prevSign = 0;
    v->currSign = 0;
    v->nSamples = 0;
    v->nSamplesMin = 0;
    v->nSamplesMax = 0;
    v->inverse_nSamples = 0;
    v->sqrt_inverse_nSamples = 0;
    v->pRmsSumMul = 0;
    v->acFreqSum = 0;
    v->acFreqAvg = 0;
    v->jitterCount = 0;
    v->emaFilterMultiplier = 0;
}

//! 配置电力测量模块
//! \param *v 指向POWER_ANALYZER结构的指针
//! \param isrFrequency SPLL模块运行的频率
//! \param threshold 避免零交叉问题的阈值
//! \param gridMaxFreq 最大电网频率
//! \param gridMinFreq 最小电网频率
//! \return 无
void POWER_ANALYZER_config(POWER_ANALYZER *v,float32_t isrFrequency,float32_t threshold,float32_t gridMaxFreq,float32_t gridMinFreq)
{
    v->sampleFreq = (float32_t)(isrFrequency);
    v->threshold = (float32_t)(threshold);
    v->nSamplesMax = isrFrequency / gridMinFreq;
    v->nSamplesMin = isrFrequency / gridMaxFreq;
    v->emaFilterMultiplier = 2.0f / isrFrequency;
}

//! 使用POWER_ANALYZER模块进行计算
//! \param *v 指向POWER_ANALYZER结构的指针
//! \return 无
void POWER_ANALYZER_run(POWER_ANALYZER *v)
{
    arm_abs_f32((float32_t*)&(v->v), (float32_t*)&(v->vNorm), 1);
    arm_abs_f32((float32_t*)&(v->i), (float32_t*)&(v->iNorm), 1);

    v->currSign = (v->v > v->threshold) ? 1 : 0;
    v->nSamples++;
    v->vSum += v->vNorm;
    v->vSqrSum += (v->vNorm * v->vNorm);
    v->vEma += (v->emaFilterMultiplier * (v->vNorm - v->vEma));
    v->iSqrSum += (v->iNorm * v->iNorm);
    v->pSum += (v->i * v->v);
    v->zcd = 0;

    if ((v->prevSign != v->currSign) && (v->currSign == 1))
    {
        if (v->nSamplesMin < v->nSamples)
        {
            v->zcd = 1;
            v->inverse_nSamples = 1.0f / v->nSamples;
            arm_sqrt_f32((float32_t)v->inverse_nSamples, (float32_t*)&(v->sqrt_inverse_nSamples));
            v->vAvg = (v->vSum * v->inverse_nSamples);
            arm_sqrt_f32((float32_t)v->vSqrSum, (float32_t*)&(v->internum));
            v->vRms = v->sqrt_inverse_nSamples * v->internum;
            arm_sqrt_f32((float32_t)v->iSqrSum, (float32_t*)&(v->internum));
            v->iRms = v->internum * v->sqrt_inverse_nSamples;
            v->pRmsSumMul = v->pRmsSumMul + (v->pSum * v->inverse_nSamples);
            v->vaSumMul = v->vaSumMul + v->vRms * v->iRms;
            v->acFreq = (v->sampleFreq * v->inverse_nSamples);
            v->acFreqSum = v->acFreqSum + v->acFreq;

            v->slewPowerUpdate++;

            if (v->slewPowerUpdate >= 100)
            {
                v->slewPowerUpdate = 0;
                v->pRms = (v->pRmsSumMul * 0.01f);
                v->pRmsSumMul = 0;
                v->vaRms = v->vaSumMul * 0.01f;
                v->vaSumMul = 0;
                v->powerFactor = v->pRms / v->vaRms;
                v->acFreqAvg = v->acFreqSum * 0.01f;
                v->acFreqSum = 0;
            }

            v->jitterCount = 0;

            v->nSamples = 0;
            v->vSum = 0;
            v->vSqrSum = 0;
            v->iSqrSum = 0;
            v->pSum = 0;
        }
        else
        {
            if (v->jitterCount < 30)
            {
                v->jitterCount++;
            }
            v->nSamples = 0;
        }
    }

    if (v->nSamples > v->nSamplesMax || v->jitterCount > 20)
    {
        v->vRms = 0;
        v->vAvg = 0;
        v->vEma = 0;
        v->acFreq = 0;
        v->iRms = 0;
        v->pRms = 0;
        v->vaRms = 0;
        v->powerFactor = 0;

        v->zcd = 0;
        v->vSum = 0;
        v->vSqrSum = 0;
        v->iSqrSum = 0;
        v->pSum = 0;
        v->vaSumMul = 0;
        v->pRmsSumMul = 0;
        v->acFreqAvg = 0;
        v->acFreqSum = 0;
        v->nSamples = 0;
        v->jitterCount = 0;
    }

    v->prevSign = v->currSign;
}

