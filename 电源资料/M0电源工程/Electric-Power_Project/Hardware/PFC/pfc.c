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
    // �ź�������
    // ʹ����ɢ���״��ݺ������������ź� grid_volt_sen���õ���������ź� ac_u �� ac_qu
    spll_obj->ac_u = discrete_2order_tf(grid_volt_sen, &(spll_obj->sogi_u_coeff), &(spll_obj->sogi_u_data));
    spll_obj->ac_qu = discrete_2order_tf(grid_volt_sen, &(spll_obj->sogi_qu_coeff), &(spll_obj->sogi_qu_data));

    // �Ӧ�������ϵ�任��d-q����ϵ
    spll_obj->u_d = spll_obj->ac_u * spll_obj->cos_theta + spll_obj->ac_qu * spll_obj->sin_theta;
    spll_obj->u_q = -spll_obj->ac_u * spll_obj->sin_theta + spll_obj->ac_qu * spll_obj->cos_theta;

    // PI ������������q ���ѹ�� d ���ѹ���� tanf(acosf(PF))
    // ���������� d ���ѹ��ʵ�ʵ� q ���ѹ֮��Ĳ���
    float spll_diff; 
		if(mode==0) spll_diff = spll_obj->u_d * tanf(acosf(PF)) - spll_obj->u_q;
		if(mode==1) spll_diff = spll_obj->u_d * tanf(acosf(-PF)) - spll_obj->u_q;
    // ���� PI �������Ļ��ֲ���
    spll_obj->spll_integrator += spll_diff * spll_obj->spll_ki;

    // ���� PI ���������������Ƶ�ʹ���ֵ
    spll_obj->pll_freq_out = spll_diff * spll_obj->spll_kp + spll_obj->spll_integrator;

    // ������λ �ȣ�����Ƶ�ʹ���ֵ������
    spll_obj->theta -= (spll_obj->pll_freq_out + 0.5f) * value_2pi * spll_obj->delta_t;

    // �Ƕȹ�һ������ �� ������ [0, 2��) ������
    if (spll_obj->theta > value_2pi)
    {
        spll_obj->theta -= value_2pi;
    }
    else if (spll_obj->theta < 0)
    {
        spll_obj->theta += value_2pi;
    }

    // �������Ǻ���ֵ�������µ� cos(��) �� sin(��)
    spll_obj->cos_theta = cosf(spll_obj->theta);
    spll_obj->sin_theta = sinf(spll_obj->theta);
}

//�����������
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

//�����������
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

//�����������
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
