#include "pid.h"

/*******************************************************λ��ʽPID*********************************************/
void pid_init(PID_CONTROLLER *pid, float32_t kp, float32_t ki, float32_t kd, float32_t dt, float32_t out_min, float32_t out_max, float32_t int_min, float32_t int_max) 
{
    pid->kp = kp;
    pid->ki = ki;
    pid->kd = kd; // ��ʼ��΢������
    pid->dt = dt;
    pid->integral = 0.0f;
    pid->previous_error = 0.0f;
    pid->out_min = out_min;
    pid->out_max = out_max;
    pid->int_min = int_min;
    pid->int_max = int_max;
}


float32_t pid_controller(PID_CONTROLLER *pid, float32_t setpoint, float32_t measurement) 
{
    float32_t error = setpoint - measurement;
    pid->integral += error * pid->dt;

    // ���ƻ���������
    if (pid->integral > pid->int_max) 
		{
        pid->integral = pid->int_max;
    } 
		else if (pid->integral < pid->int_min) 
		{
        pid->integral = pid->int_min;
    }

    float32_t derivative = (error - pid->previous_error) / pid->dt;
    float32_t output = pid->kp * error + pid->ki * pid->integral + pid->kd * derivative;

    // ���ƿ���������
    if (output > pid->out_max) 
		{
        output = pid->out_max;
        // �����ֱ���
        pid->integral -= error * pid->dt; // �����������Է�ֹ�����ۻ�
    } 
		else if (output < pid->out_min) 
		{
        output = pid->out_min;
        // �����ֱ���
        pid->integral -= error * pid->dt; // �����������Է�ֹ�����ۻ�
    }

    pid->previous_error = error; // ����֮ǰ������

    return output;
}


 void PID_1_Init(PID_TypeDef_1 *pid,float32_t Kp,float32_t Ki,float Kd,float32_t max,float32_t min)
 {
     pid->P=Kp;
     pid->I=Ki;
	   pid->D=Kd;
     pid->OutputMax=max;
     pid->OutputMin=min;
 }

 void PID_1_clc(PID_TypeDef_1 *pid)
 {
     pid->P=0;
     pid->I=0;
	   pid->D=0;
     pid->OutputMax=0;
     pid->OutputMin=0;
     pid->LastError=0;
     pid->Output=0;
 }
 
float32_t PIDCal(PID_TypeDef_1 *pid, float32_t NowValue, float32_t AimValue)     
{
    float32_t iError;                       
    float32_t cal;                          
    float32_t dError; // ������΢����������

    iError = AimValue - NowValue; // ��ǰ����
    dError = iError - pid->LastError; // ΢������

    // ����������������������P��I��D��
    cal = (pid->P * dError) + (pid->I * iError) + (pid->D * (dError - pid->PrevError));
    
    // ��������ֵ
    pid->PrevError = pid->LastError; // ������һ������
    pid->LastError = iError;

    // ����������
    pid->Output -= cal;

    // ����������Χ
    pid->Output = pid->Output > pid->OutputMax ? pid->OutputMax : pid->Output;  
    pid->Output = pid->Output < pid->OutputMin ? pid->OutputMin : pid->Output; 

    return pid->Output;                  
}


/*******************************************************����ʽPID*********************************************/

// ��ѹ��
PI_CTRL_DATA_DEF vloop_pi = {
	0, 
	VLOOP_KP,
	VLOOP_KI,
	Vloop_UP, 
	Vloop_LOW, 
	0,
	0,
	0,
	0,
	0
};

// ������
PI_CTRL_DATA_DEF iloop_pi = {
	0, 
	ILOOP_KP,
	ILOOP_KI,
	Iloop_UP,  
	Iloop_LOW, 
	0,
	0,
	0,
	0,
	0
};

AC_DC_CTRL_DEF g_acdc_ctrlpar = {
	0,
	50.0f,
	0,
	0,
	0,
	0,
};

float32_t pi_func(PI_CTRL_DATA_DEF *pi, float32_t ref, float32_t fbk)
{

	/* proportional term */
	pi->up = ref - fbk;

	/* integral term */
	pi->ui = (pi->Ki * pi->up) + pi->ui;

	pi->temp_p = pi->up * pi->Kp;

	pi->temp_imax = pi->Umax - pi->temp_p;
	pi->temp_imin = pi->Umin - pi->temp_p;

	// ���ֿ�����
	if (pi->ui < pi->temp_imin)
		pi->ui = pi->temp_imin;
	if (pi->ui > pi->temp_imax)
		pi->ui = pi->temp_imax;

	/* control output */
	pi->Out = pi->temp_p + pi->ui;

	if (pi->Out < pi->Umin)
		pi->Out = pi->Umin;
	if (pi->Out > pi->Umax)
		pi->Out = pi->Umax;

	return (pi->Out);
}

float32_t acdc_bidirect_ctrl(AC_DC_CTRL_DEF *ctrlpar, float32_t va)
{
    // ����PI���ƺ��������������趨ֵ
    float i_set =pi_func(&vloop_pi, ctrlpar->vbus_ref, ctrlpar->vbus);
    // ���������ο�ֵ
    float iacr = ctrlpar->sintheta * i_set;
    // ������������
    float Iac_err = iacr - ctrlpar->iac;
    // ����ĸ�ߵ�ѹ��ռ�ձȱ���
    float Voz;
    float D2;
    // ��ȡĸ�ߵ�ѹ
    Voz = ctrlpar->vbus; 
    // ֱ�Ӽ���ռ�ձ�
    D2 = ctrlpar->vac / Voz - (Iac_err) / (Voz * Iloop_K);
    // D2 = (ctrlpar->vac * Iloop_K - Iac_err) / (Voz * Iloop_K);
    // ���ؼ����õ���ռ�ձ�
    return D2;
}


/******************************************************************************
		 ����˵������ѹ����ʼ������
		 �������ݣ���ѹ��PID�ṹ��
		 ����ֵ��  ��
 *****************************************************************************/
void UPID_init(PID_TypeDef *p)
{
	p->kp = 0.005;
	p->ki = 0.00;
	p->kd = 0.000;
	p->initial_value = 40;
	p->L_different = 0;
	p->LL_different = 0;
}
/******************************************************************************
		 ����˵������������ʼ������
		 �������ݣ�������PID�ṹ��
		 ����ֵ��  ��
 *****************************************************************************/
void IPID_init(PID_TypeDef *p)
{
	p->kp = 5;
	p->ki = 0.0005;
	p->kd = 0.000;
	p->initial_value = 2;
	p->L_different = 0;
	p->LL_different = 0;
}
/******************************************************************************
		 ����˵��������PID������������ֵ�����ݵ�ǰֵ���趨ֵ���Լ�PID�������Ĳ���������PID������������
		 �������ݣ�PID�ṹ��
		 ����ֵ��  PID��ֵ
 *****************************************************************************/
float32_t PID_count(PID_TypeDef *p)
{
	float32_t value;
	p->different = p->initial_value - p->current_value;

	value = (p->different - p->L_different) * p->kp + p->different * p->ki + p->kd * (p->different - 2 * p->L_different + p->LL_different);

	p->LL_different = p->L_different;
	
	p->L_different = p->different;

	return value;
}
void QPR_Init(QPRController *controller, float Kp, float Kr, float wc, float w0, float Ts) 
{
                      
    controller->Kp = Kp;
    controller->Kr = Kr;
    controller->wc = wc;
    controller->w0 = w0;
    controller->Ts = Ts;

    // ������ɢ��ϵ��
    float Ts_sq = Ts * Ts;
    controller->D0 = 4.0f / Ts_sq + 4.0f * wc / Ts + w0 * w0;
    

    controller->a1 = (-8.0f / Ts_sq + 2.0f * w0 * w0) / controller->D0;
    controller->a2 = (4.0f / Ts_sq - 4.0f * wc / Ts + w0 * w0) / controller->D0;
controller->cx0=(4.0*controller->Kp + controller->Ts*controller->Ts*controller->Kp*controller->w0*controller->w0 + 
	4.0*controller->Ts*controller->Kp*controller->wc + 4.0*controller->Ts*controller->Kr*controller->wc)/
	(controller->Ts*controller->Ts*controller->w0*controller->w0 + 4.0*controller->wc*controller->Ts + 4.0);
 controller->cx1=(2.0*controller->Kp*controller->Ts*controller->Ts*controller->w0*controller->w0 - 8.0*controller->Kp)/
	(controller->Ts*controller->Ts*controller->w0*controller->w0 + 4.0*controller->wc*controller->Ts + 4.0);
 controller->cx2=(4.0*controller->Kp+controller->Ts*controller->Ts*controller->Kp*controller->w0*controller->w0
	- 4.0*controller->Ts*controller->Kp*controller->wc - 4.0*controller->Ts*controller->Kr*controller->wc)/
	(controller->Ts*controller->Ts*controller->w0*controller->w0 + 4.0*controller->wc*controller->Ts + 4.0);
    // ��ʼ��״̬����
    controller->e_prev1 = 0.0f;
    controller->e_prev2 = 0.0f;
    controller->y_prev1 = 0.0f;
    controller->y_prev2 = 0.0f;
}

// ����QPR����������������
float QPR_Update(QPRController *controller, float error) 
{
    // ����г�񲿷�����    

//	controller->b0 = (4.0f * controller->Kr * controller->wc) / (controller->Ts * controller->D0);
 
    float y_resonant = -(controller->a1)*(controller->y_prev1) - controller->a2*(controller->y_prev2) + controller->cx0*(error) + controller->cx1*(controller->e_prev1) + controller->cx2*(controller->e_prev2);

    // ������ = ������ + г����
    float output =  y_resonant;

    // ��������״̬
    controller->e_prev2 = controller->e_prev1;
    controller->e_prev1 = error;

    // ����г������״̬
    controller->y_prev2 = controller->y_prev1;
    controller->y_prev1 = y_resonant;

    return output;
}
void duty1_PID_init(PID_TypeDef *p)
{
	p->kp = 1.5;
	p->ki = 0.2;
	p->kd = 0.000;
	p->initial_value = 30;
	p->L_different = 0;
	p->LL_different = 0;
}
void acacI_PID_init(PID_TypeDef *p)
{
	p->kp = 0.08;
	p->ki = 0.00015000;
	p->kd = 0.0000;
	p->initial_value = 1;
	p->L_different = 0;
	p->LL_different = 0;
}

