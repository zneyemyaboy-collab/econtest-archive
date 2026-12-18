#include "pfc.h"

// Function description :
void sogi_pll_init(SOGI_PLL_DATA_DEF *spll_obj, float grid_freq, float ts)
{
    spll_obj->grid_freq = grid_freq;
    spll_obj->delta_t = ts;

    spll_obj->sogi_u_coeff.gain = SIGO_U_GAIN;
    spll_obj->sogi_u_coeff.B0 = SIGO_U_B0;
    spll_obj->sogi_u_coeff.B1 = SIGO_U_B1;
    spll_obj->sogi_u_coeff.B2 = SIGO_U_B2;

    spll_obj->sogi_u_coeff.A1 = SIGO_U_A1;
    spll_obj->sogi_u_coeff.A2 = SIGO_U_A2;

    spll_obj->sogi_qu_coeff.gain = SIGO_QU_GAIN;
    spll_obj->sogi_qu_coeff.B0 = SIGO_QU_B0;
    spll_obj->sogi_qu_coeff.B1 = SIGO_QU_B1;
    spll_obj->sogi_qu_coeff.B2 = SIGO_QU_B2;

    spll_obj->sogi_qu_coeff.A1 = SIGO_QU_A1;
    spll_obj->sogi_qu_coeff.A2 = SIGO_QU_A2;

    spll_obj->spll_kp = ssrf_kp;
    spll_obj->spll_ki = sser_ki;
		
    spll_obj->spp_freq_max_limt = ssrf_up_limt;
    spll_obj->spll_freq_min_limt = ssrf_low_limt;
}

// sogi_pll_init(&spll_data, 50.0, ssrf_ts);

float discrete_2order_tf(const float input, DIS_2ORDER_TF_COEF_DEF *coeff, DIS_2ORDER_TF_DATA_DEF *data)
{
    // w0 = x(0) - A1 * W1 - A2 * W2
    data->w0 = input - coeff->A1 * data->w1 - coeff->A2 * data->w2;

    // Y(0) = Gain * (B0 * W0 + B1 * W1 + B2 * W2)
    data->output = coeff->gain * (coeff->B0 * data->w0 + coeff->B1 * data->w1 + coeff->B2 * data->w2);

    data->w2 = data->w1;
    data->w1 = data->w0;

    return (data->output);
}

// sogo pll
void spll_sogi_func(SOGI_PLL_DATA_DEF *spll_obj, float grid_volt_sen)
{
    // signal genertor
    spll_obj->ac_u = discrete_2order_tf(grid_volt_sen, &(spll_obj->sogi_u_coeff), &(spll_obj->sogi_u_data));
    spll_obj->ac_qu = discrete_2order_tf(grid_volt_sen, &(spll_obj->sogi_qu_coeff), &(spll_obj->sogi_qu_data));

    // Park transfrom from alpha beta tp d-q axis
    spll_obj->u_d = spll_obj->ac_u * spll_obj->cos_theta + spll_obj->ac_qu * spll_obj->sin_theta;
    spll_obj->u_q = -spll_obj->ac_u * spll_obj->sin_theta + spll_obj->ac_qu * spll_obj->cos_theta;

    // pi ctrol q to 0
    float spll_diff = 0 - spll_obj->u_q;

    spll_obj->spll_integrator += spll_diff * spll_obj->spll_ki;

    spll_obj->pll_freq_out = spll_diff * spll_obj->spll_kp + spll_obj->spll_integrator;

    spll_obj->theta -= (spll_obj->pll_freq_out + 0.5f) * value_2pi * spll_obj->delta_t;

    if (spll_obj->theta > value_2pi)
    {
        spll_obj->theta -= value_2pi;
    }
    else if (spll_obj->theta < 0)
    {
        spll_obj->theta += value_2pi;
    }

    spll_obj->cos_theta = cosf(spll_obj->theta);
    spll_obj->sin_theta = sinf(spll_obj->theta);
}

// sogo pll
void spll_sogi_PF(SOGI_PLL_DATA_DEF *spll_obj, float grid_volt_sen, float PF,uint8_t mode)
{
    // 信号生成器
    // 使用离散二阶传递函数处理输入信号 grid_volt_sen，得到处理后的信号 ac_u 和 ac_qu
    spll_obj->ac_u = discrete_2order_tf(grid_volt_sen, &(spll_obj->sogi_u_coeff), &(spll_obj->sogi_u_data));
    spll_obj->ac_qu = discrete_2order_tf(grid_volt_sen, &(spll_obj->sogi_qu_coeff), &(spll_obj->sogi_qu_data));

    // 从αβ坐标系变换到d-q坐标系
    spll_obj->u_d = spll_obj->ac_u * spll_obj->cos_theta + spll_obj->ac_qu * spll_obj->sin_theta;
    spll_obj->u_q = -spll_obj->ac_u * spll_obj->sin_theta + spll_obj->ac_qu * spll_obj->cos_theta;

    // PI 控制器处理，q 轴电压到 d 轴电压乘以 tanf(acosf(PF))
    // 计算期望的 d 轴电压和实际的 q 轴电压之间的差异
    float spll_diff; 
		if(mode==0) spll_diff = spll_obj->u_d * tanf(acosf(PF)) - spll_obj->u_q;
		if(mode==1) spll_diff = spll_obj->u_d * tanf(acosf(-PF)) - spll_obj->u_q;
    // 更新 PI 控制器的积分部分
    spll_obj->spll_integrator += spll_diff * spll_obj->spll_ki;

    // 计算 PI 控制器的输出，即频率估计值
    spll_obj->pll_freq_out = spll_diff * spll_obj->spll_kp + spll_obj->spll_integrator;

    // 更新相位 θ，根据频率估计值来调整
    spll_obj->theta -= (spll_obj->pll_freq_out + 0.5f) * value_2pi * spll_obj->delta_t;

    // 角度归一化，将 θ 限制在 [0, 2π) 区间内
    if (spll_obj->theta > value_2pi)
    {
        spll_obj->theta -= value_2pi;
    }
    else if (spll_obj->theta < 0)
    {
        spll_obj->theta += value_2pi;
    }

    // 更新三角函数值，计算新的 cos(θ) 和 sin(θ)
    spll_obj->cos_theta = cosf(spll_obj->theta);
    spll_obj->sin_theta = sinf(spll_obj->theta);
}

//计算求均方根
float cac_rms(float x)
{
    static float fs = 20000.0f;
    static float times = 0;
    static float sum = 0.0f;
    static float rms = 0.0f;
    float temp;

    temp = x * x;
    sum += temp;

    times += 1.0f;
    if (times >= fs)
    {
        temp = sum / times;
        rms = temp;
        times = fs - 1.0f;
        sum = rms * times;
    }
    return sqrt(rms);
}

//计算求均方根
float cac_rms_Io(float x)
{
    static float fs = 20000.0f;
    static float times = 0;
    static float sum = 0.0f;
    static float rms = 0.0f;
    float temp;

    temp = x * x;
    sum += temp;

    times += 1.0f;
    if (times >= fs)
    {
        temp = sum / times;
        rms = temp;
        times = fs - 1.0f;
        sum = rms * times;
    }
    return sqrt(rms);
}

//计算求均方根
float cac_rms_Io1(float x)
{
    static float fs = 20000.0f;
    static float times = 0;
    static float sum = 0.0f;
    static float rms = 0.0f;
    float temp;

    temp = x * x;
    sum += temp;

    times += 1.0f;
    if (times >= fs)
    {
        temp = sum / times;
        rms = temp;
        times = fs - 1.0f;
        sum = rms * times;
    }
    return sqrt(rms);
}
float cac_rms_U(float x)
{
    static float fs = 20000.0f;
    static float times = 0;
    static float sum = 0.0f;
    static float rms = 0.0f;
    float temp;

    temp = x * x;
    sum += temp;

    times += 1.0f;
    if (times >= fs)
    {
        temp = sum / times;
        rms = temp;
        times = fs - 1.0f;
        sum = rms * times;
    }
    return sqrt(rms);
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