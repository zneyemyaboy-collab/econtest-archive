#ifndef __PID_H__
#define __PID_H__

#include <stdint.h>
#include "ti_msp_dl_config.h"


typedef float float32_t;


/*******************************************************λ��ʽPID*********************************************/
typedef struct {
    float32_t kp;        // ��������
    float32_t ki;        // ��������
    float32_t kd;        // ΢������
    float32_t integral;  // ������
    float32_t previous_error; // ��һ�����
    float32_t dt;        // ʱ�䲽��
    float32_t int_max;   // �����������
    float32_t int_min;   // ������С����
    float32_t out_max;   // ����������
    float32_t out_min;   // �����С����
} PID_CONTROLLER;

void pid_init(PID_CONTROLLER *pid, float32_t kp, float32_t ki, float32_t kd, float32_t dt, float32_t out_min, float32_t out_max, float32_t int_min, float32_t int_max);
float32_t pid_controller(PID_CONTROLLER *pid, float32_t setpoint, float32_t measurement);

/*******************************************************����ʽPID*********************************************/
#define VLOOP_KP 0.7f
#define VLOOP_KI 0.0001f // ���ӿ��Լ�С����0.5-1.0����С���Լ��ٵ�Ƶ�Ʋ�
#define Vloop_UP 4.3f
#define Vloop_LOW -4.3f

#define ILOOP_KP 1.0f
#define ILOOP_KI 0.01f // ���ӿ��Լ�С����0.5-1.0����С���Լ��ٵ�Ƶ�Ʋ�
#define Iloop_UP 50.0f
#define Iloop_LOW -50.0f

#define Iloop_K 8 // L=1.6mH  Ts=1/20000  K= Ts/L

typedef struct PI_CTRL_DATA_TAG
{
	float32_t Out;	// ��������������
	float32_t Kp;	  // ������������������
	float32_t Ki;  	// ���������ֻ�������
	float32_t Umax; // �������������
	float32_t Umin; // �������������
	float32_t up;	  // ���ݣ������������
	float32_t ui;	  // ���ݣ����ֻ������
	float32_t temp_p;    // ��ʱ�������������ڼ����м�ֵ
	float32_t temp_imax; // ��ʱ���������ֻ������޼����м�ֵ
	float32_t temp_imin; // ��ʱ���������ֻ������޼����м�ֵ
} PI_CTRL_DATA_DEF;

typedef struct AC_DC_CTRL_TAG
{
	float32_t vbus;		  // ĸ�ߵ�ѹʵʱֵ
	float32_t vbus_ref; // ĸ�ߵ�ѹ�ο�
	float32_t iac;		  // �����������
	float32_t vac;		  // ������ѹʵʱֵ
	float32_t vbus_f;
	float32_t sintheta; // ������λ���ҵ�ѹʵʱֵ ��sin(wt)��
	float32_t ctrl_vol; 
} AC_DC_CTRL_DEF;

float32_t pi_func(PI_CTRL_DATA_DEF *pi, float32_t ref, float32_t fbk);
float32_t acdc_bidirect_ctrl(AC_DC_CTRL_DEF *ctrlpar, float32_t va);

extern PI_CTRL_DATA_DEF vloop_pi;
extern PI_CTRL_DATA_DEF iloop_pi;
extern AC_DC_CTRL_DEF g_acdc_ctrlpar;


typedef struct _PID
{
	float32_t kp;								        // �������
	float32_t ki;								        // �������
	float32_t kd;								        // ����΢��
	float32_t initial_value;					  // ��ʼ�����ѹ��AD����ֵ��//����У׼���������ѹ;Ĭ��160
	float32_t current_value;					  // ��ǰֵ
	float32_t different, L_different, LL_different; // ���ֵ,EK,EK-1,EK-2
} PID_TypeDef;



typedef struct {
    float Kp;       // ��������
    float Kr;       // г������
    float wc;       // ��ֹƵ�ʣ�rad/s��
    float w0;       // г��Ƶ�ʣ�rad/s��
    float Ts;       // ����ʱ�䣨�룩
    float b0;       // ����ϵ��
    float a1;       // ��ĸϵ�� a1
    float a2;       // ��ĸϵ�� a2
    float e_prev1;  // e[n-1]
    float e_prev2;  // e[n-2]
    float y_prev1;  // y_resonant[n-1]
    float y_prev2;  // y_resonant[n-2]
	  float D0;
	float  cx0;
float  cx1;
float  cx2;
} QPRController;
void QPR_Init(QPRController *controller, float Kp, float Kr, float wc, float w0, float Ts);
float QPR_Update(QPRController *controller, float error);


typedef struct _PI
{
    float32_t P;             
    float32_t I;             
    float32_t OutputMax;      
    float32_t OutputMin;    
    float32_t LastError;    
    float32_t Output;    
} PI_TypeDef;


typedef struct {
    float32_t P;         // ����ϵ��
    float32_t I;         // ����ϵ��
    float32_t D;         // ΢��ϵ��
    float32_t LastError; // ��һ�����
    float32_t PrevError; // ǰһ�����
    float32_t Output;    // ��ǰ���
    float32_t OutputMax; // ������
    float32_t OutputMin; // ��С���
} PID_TypeDef_1;



float32_t PID_count(PID_TypeDef *p); //PID�㷨
void UPID_init(PID_TypeDef *p);      //��ʼ����ѹ������
void IPID_init(PID_TypeDef *p);      //��ʼ������������
void duty1_PID_init(PID_TypeDef *p);
void acacI_PID_init(PID_TypeDef *p);
 void PID_1_Init(PID_TypeDef_1 *pid,float32_t Kp,float32_t Ki,float Kd,float32_t max,float32_t min);
void PID_1_clc(PID_TypeDef_1 *pid);
float32_t PIDCal(PID_TypeDef_1 *pid, float32_t NowValue, float32_t AimValue) ;
#endif // __PI_H__
