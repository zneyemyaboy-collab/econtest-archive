#include "pfc.h"

// Function description :
void sogi_pll_init(SOGI_PLL_DATA_DEF *spll_obj, float32_t grid_freq, float32_t ts)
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

float32_t discrete_2order_tf(const float32_t input, DIS_2ORDER_TF_COEF_DEF *coeff, DIS_2ORDER_TF_DATA_DEF *data)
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
void spll_sogi_func(SOGI_PLL_DATA_DEF *spll_obj, float32_t grid_volt_sen)
{
    // signal genertor
    spll_obj->ac_u = discrete_2order_tf(grid_volt_sen, &(spll_obj->sogi_u_coeff), &(spll_obj->sogi_u_data));
    spll_obj->ac_qu = discrete_2order_tf(grid_volt_sen, &(spll_obj->sogi_qu_coeff), &(spll_obj->sogi_qu_data));

    // Park transfrom from alpha beta tp d-q axis
    spll_obj->u_d = spll_obj->ac_u * spll_obj->cos_theta + spll_obj->ac_qu * spll_obj->sin_theta;
    spll_obj->u_q = -spll_obj->ac_u * spll_obj->sin_theta + spll_obj->ac_qu * spll_obj->cos_theta;

    // pi ctrol q to 0
    float32_t spll_diff = 0 - spll_obj->u_q;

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

    spll_obj->cos_theta = arm_cos_f32(spll_obj->theta);
    spll_obj->sin_theta = arm_sin_f32(spll_obj->theta);
}

// sogo pll
void spll_sogi_PF(SOGI_PLL_DATA_DEF *spll_obj, float32_t grid_volt_sen, float32_t PF,uint8_t mode)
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
    float32_t spll_diff; 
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
    spll_obj->cos_theta = arm_cos_f32(spll_obj->theta);
    spll_obj->sin_theta = arm_sin_f32(spll_obj->theta);
}

//计算求均方根
float32_t cac_rms_Ua(float32_t x)
{
    static float32_t fs = 20000.0f;
    static float32_t times = 0;
    static float32_t sum = 0.0f;
    static float32_t rms = 0.0f;
    float32_t temp;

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
float32_t cac_rms_Ub(float32_t x)
{
    static float32_t fs = 20000.0f;
    static float32_t times = 0;
    static float32_t sum = 0.0f;
    static float32_t rms = 0.0f;
    float32_t temp;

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
float32_t cac_rms_Uc(float32_t x)
{
    static float32_t fs = 20000.0f;
    static float32_t times = 0;
    static float32_t sum = 0.0f;
    static float32_t rms = 0.0f;
    float32_t temp;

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
float32_t cac_rms_Udc(float32_t x)
{
    static float32_t fs = 20000.0f;
    static float32_t times = 0;
    static float32_t sum = 0.0f;
    static float32_t rms = 0.0f;
    float32_t temp;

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
float32_t cac_rms_Ia(float32_t x)
{
    static float32_t fs = 20000.0f;
    static float32_t times = 0;
    static float32_t sum = 0.0f;
    static float32_t rms = 0.0f;
    float32_t temp;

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
float32_t cac_rms_Ib(float32_t x)
{
    static float32_t fs = 20000.0f;
    static float32_t times = 0;
    static float32_t sum = 0.0f;
    static float32_t rms = 0.0f;
    float32_t temp;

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
float32_t cac_rms_Ic(float32_t x)
{
    static float32_t fs = 20000.0f;
    static float32_t times = 0;
    static float32_t sum = 0.0f;
    static float32_t rms = 0.0f;
    float32_t temp;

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