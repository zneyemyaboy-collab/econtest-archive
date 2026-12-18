/*
 * sfuntmpl_basic.c: Basic 'C' template for a level 2 S-function.
 *
 * Copyright 1990-2013 The MathWorks, Inc.
 */


/*
 * You must specify the S_FUNCTION_NAME as the name of your S-function
 * (i.e. replace sfuntmpl_basic with the name of your S-function).
 */
#ifndef MY_m_H
#define MY_m_H
void my_board_init(void);
void main_circle_func(void);
void MY_IRQHandler(void);
#define my_sin sinf
#define my_cos cosf
#define LED1_ON   led1_on()
#define LED2_ON   led2_on()
#define LED3_ON   led3_on()
#define LED1_OFF  led1_off()
#define LED2_OFF  led2_off()
#define LED3_OFF  led3_off()
#define LED1_TOG  led1_tog()
#define LED2_TOG  led2_tog()
#define LED3_TOG  led3_tog()
#define MYBOARD_ADC1 *SMYBOARD_ADC1
#define MYBOARD_ADC2 *SMYBOARD_ADC2
#define MYBOARD_ADC3 *SMYBOARD_ADC3
#define MYBOARD_ADC4 *SMYBOARD_ADC4
#define MYBOARD_ADC5 *SMYBOARD_ADC5
#define MYBOARD_ADC6 *SMYBOARD_ADC6
#define MYBOARD_ADC7 *SMYBOARD_ADC7
#define MYBOARD_ADC8 *SMYBOARD_ADC8
#define MYBOARD_ADC9 *SMYBOARD_ADC9
#define MYBOARD_ADC10 *SMYBOARD_ADC10
#define LED1 *SLED1
#define LED2 *SLED2
#define LED3 *SLED3
#define PWM_UPDATE_CHANNELA 1
#define PWM_UPDATE_CHANNELB 2
#define PWM_UPDATE_CHANNELC 3
#define PWM_UPDATE_CHANNELD 4
#define PWM_CHANNELA 0x01
#define PWM_CHANNELB 0x02
#define PWM_CHANNELC 0x04
#define PWM_CHANNELD 0x08

#include <math.h>
/*
 * Need to include simstruc.h for the definition of the SimStruct and
 * its associated macro definitions.
 */
#include "simstruc.h"
//#include "my_board.h"
typedef struct PI
{
    float P;              //Kp系数
    float I;              //Ki系数
    float OutputMax;      //输出最大值，用于限幅	
    float OutputMin;      //输出最小值，用于限幅	
    float LastError;     //前一次误差    
    float Output;     //前两次误差
}PI;
 void PI_Init(PI *pid,float Kp,float Ki,float max,float min)
 {
     pid->P=Kp;
     pid->I=Ki;
     pid->OutputMax=max;
     pid->OutputMin=min;
 }
 void PI_clc(PI *pid)
 {
     pid->P=0;
     pid->I=0;
     pid->OutputMax=0;
     pid->OutputMin=0;
     pid->LastError=0;
     pid->Output=0;
     
 }

float IncPIDCal(PI *pid, float NowValue, float AimValue)     
{
	float iError;                          //当前误差值
	float cal;                           //控制输出增量值
	iError =AimValue -NowValue;            //目标值与当前值之差
	cal = (pid->P * (iError-pid->LastError) )              //E[k]项
			+(pid->I * iError) ;     //E[k-1]项
	pid->LastError = iError;
    pid->Output+=cal;
    pid->Output = pid->Output > pid->OutputMax?pid->OutputMax:pid->Output;  //控制输出上限幅
    pid->Output = pid->Output <pid->OutputMin?pid->OutputMin:pid->Output; //控制输出下限幅
	return(pid->Output);                         //返回增量值

}


typedef struct
{
float a;
float b;
float c;
float alpha;
float beta;
} abc_to_alpha_beta_struct; 
typedef unsigned char		u8;
typedef unsigned short	u16;
typedef unsigned int		u32;
typedef	unsigned long		u64;
typedef float			float32;
typedef double  		float64;


typedef  struct {
    float v;           //!< Input: Voltage Sine Signal
    float i;           //!< Input Current Signal
    float sampleFreq;  //!< Input: Signal Sampling Freq
    float threshold;   //!< Input: Voltage level corresponding to zero i/p
    float vRms;        //!< Output: RMS Value
    float vAvg;        //!< Output: Average Value
    float vEma;        //!< Output: Exponential Moving Average Value
    float acFreq;      //!< Output: Signal Freq
    float acFreqAvg;   //!< Output: Signal Freq
    float iRms;        //!< Output: RMS Value of current
    float pRms;        //!< Output: RMS Value of input power
    float vaRms;       //!< Output: RMS VA
    float powerFactor; //!< Output: powerFactor
    int  zcd;          //!< Output: Zero Cross detected
    
    float vSum;        //!< Internal : running sum for vac calculation over one sine cycles
    float vSqrSum;     //!< Internal : running sum for vacc square calculation over one sine cycle
    float iSqrSum;     //!< Internal : running sum for Iacc_rms calculation over one sine cycle
    float acFreqSum;   //!< Internal : running sum of acFreq
    float pSum;        //!< Internal : running sum for Pacc_rms calculation over one sine cycle
    float vaSumMul;    //!< Internal : running sum for Pacc_rms calculation over one sine cycle
    float vNorm;       //!< Internal: Normalized value of the input voltage
    float iNorm;       //!< Internal: Normalized value of the input current
    int  prevSign;     //!< Internal: Flag to detect ZCD
    int  currSign;     //!< Internal: Flag to detect ZCD
    int nSamples;     //!< Internal: No of samples in one cycle of the sine wave
    int  nSamplesMin;  //!< Internal: Lowerbound for no of samples in one sine wave cycle
    int nSamplesMax;  //!< Internal: Upperbound for no of samples in one sine wave cycle
    float inverse_nSamples; //!< Internal: 1/( No of samples in one cycle of the sine wave)
    float sqrt_inverse_nSamples; //!< Internal: sqrt(1/( No of samples in one cycle of the sine wave))
    int  slewPowerUpdate; //!< Internal: used to slew update of the power value
    float pRmsSumMul; //!< Internal: used to sum Pac value over multiple sine cycles (100)
    int jitterCount; //!< Internal: used to store jitter information due to noise on input
    float emaFilterMultiplier;  //!< Internal: multiplier value used for the exponential moving average filter
} POWER_MEAS_SINE_ANALYZER;

typedef struct
{
float alpha;
float beta;
float theta;      
float cosine;  
float sine;     
float d;
float q;
} alpha_beta_to_dq_struct; 

typedef struct
{
float d;
float q;
float theta;      
float cosine;  
float  sine;     
float alpha;
float beta;
}dq_to_alpha_beta_struct; 


typedef struct
{
float ed;
float wl;
float id;
float iq;
float id_s;
float uq;
float ud;
} feedforward_and_decoupling_control_struct;


typedef struct
{
float ualpha;
float ubeta;
char N;
} sector_struct;

typedef struct
{
float Ts;
float ubeta;
float ualpha;
float udc;
float A;
float B;
float C;
float Ts_d_udc;
} alpha_beta_to_A_B_C_struct;


typedef struct
{
char N;
float A;
float B;
float C;
float Ts;
float Ta;
float Tb;
float Tc;
}FOC_struct; 


typedef struct
{
    float osg_k;
    float osg_x;
    float osg_y;
    float osg_b0;
    float osg_b2;
    float osg_a1;
    float osg_a2;
    float osg_qb0;
    float osg_qb1;
    float osg_qb2;
} SPLL_1PH_SOGI_OSG_COEFF;


typedef struct{
    float b1;
    float b0;
} SPLL_1PH_SOGI_LPF_COEFF;


typedef struct{
    float   u[3];       //!< AC input data buffer
    float   osg_u[3];   //!< Orthogonal signal generator data buffer
    float   osg_qu[3];  //!< Orthogonal signal generator quadrature data buffer
    float   u_Q[2];     //!< Q-axis component
    float   u_D[2];     //!< D-axis component
    float   ylf[2];     //!< Loop filter data storage
    float   fo;         //!< Output frequency of PLL(Hz)
    float   fn;         //!< Nominal frequency (Hz)
    float   theta;      //!< Angle output (0-2*pi)
    float   cosine;     //!< Cosine value of the PLL angle
    float   sine;       //!< Sine value of the PLL angle
    float   delta_t;    //!< Inverse of the ISR rate at which module is called
    SPLL_1PH_SOGI_OSG_COEFF osg_coeff; //!< Orthogonal signal generator coefficient
    SPLL_1PH_SOGI_LPF_COEFF lpf_coeff; //!< Loop filter coeffcient structure
} SPLL_1PH_SOGI;

void   POWER_MEAS_SINE_ANALYZER_reset(POWER_MEAS_SINE_ANALYZER *v);
void   POWER_MEAS_SINE_ANALYZER_config(POWER_MEAS_SINE_ANALYZER *v,
                                                   float isrFrequency,
                                                   float threshold,
                                                   float gridMaxFreq,
                                                   float gridMinFreq);

 void POWER_MEAS_SINE_ANALYZER_run(POWER_MEAS_SINE_ANALYZER *v);
abc_to_alpha_beta_struct abc_to_alpha_beta_struct_U;
abc_to_alpha_beta_struct abc_to_alpha_beta_struct_I;
alpha_beta_to_dq_struct alpha_beta_to_dq_struct_U;  
alpha_beta_to_dq_struct alpha_beta_to_dq_struct_I;  
dq_to_alpha_beta_struct dq_to_alpha_beta_struct_0;
feedforward_and_decoupling_control_struct feedforward_and_decoupling_control_struct_0;
sector_struct sector_struct_0;
alpha_beta_to_A_B_C_struct alpha_beta_to_A_B_C_struct_0;
FOC_struct FOC_struct_0;
SPLL_1PH_SOGI PH3_PLL;

SPLL_1PH_SOGI PHA;
SPLL_1PH_SOGI PHB;
int IRQ_FLAG=1;
int delay_FLAG=1;
const real_T* SMYBOARD_ADC1;
const real_T* SMYBOARD_ADC2;
const real_T* SMYBOARD_ADC3;
const real_T* SMYBOARD_ADC4;
const real_T* SMYBOARD_ADC5;
const real_T* SMYBOARD_ADC6;
const real_T* SMYBOARD_ADC7;
const real_T* SMYBOARD_ADC8;
const real_T* SMYBOARD_ADC9;
const real_T* SMYBOARD_ADC10;
const real_T* KEY1;
const real_T* KEY2;
const real_T* KEY3;

 real_T* PWM_1;
 real_T* PWM_2;
 real_T* PWM_3;
 real_T* PWM_4;
 real_T* SLED1;
 real_T* SLED2;
 real_T* SLED3;
 real_T* OLED1;
 real_T* OLED2;
 real_T* OLED3;
 real_T* OLED4;
 int delay_cnt;
int delay_cnt_goal=100;
 void MY_IRQHandler(void);
void abc_to_alpha_beta(abc_to_alpha_beta_struct *a); //    /in:a;b;c;/out:alpha;beta;
void alpha_beta_to_dq(alpha_beta_to_dq_struct *a);   //   /in:alpha;beta;omega;/out:d;q;
void dq_to_alpha_beta(dq_to_alpha_beta_struct *a);//     /in:d;q;/out:alpha;beta;
void feedforward_and_decoupling_control(feedforward_and_decoupling_control_struct *a,PI *pid1,PI *pid2);//    /in:ed;id*;id;iq;/out:ud;uq;
void sector(sector_struct *a);//    /in:ualpha;ubeta;/out:N;
void alpha_beta_to_A_B_C(alpha_beta_to_A_B_C_struct *a);//    /in:Ts;udc;ubeta;ualpha;/out:A;B;C;
void FOC(FOC_struct *a);//    /in:N;TI;T2;Ts;/out:Ta;Tb;Tc;
void SPLL_1PH_SOGI_reset(SPLL_1PH_SOGI *spll_obj);
void SPLL_1PH_SOGI_coeff_calc(SPLL_1PH_SOGI *spll_obj);
void SPLL_1PH_SOGI_config(SPLL_1PH_SOGI *spll_obj,float acFreq,float isrFrequency,float lpf_b0, float lpf_b1);
void SPLL_1PH_SOGI_run(SPLL_1PH_SOGI *spll_obj, float acValue);
int MY_PWM_FREQUENCY;
int ctrl_FREQUENTCY_DIV;
u8 OLEDENABLE=0;
u8 LEDENABLE=0;
u8 KEYENABLE=0;
u8 ADCENABLE=0;
u8 PWM1ENABLE=0;
u8 PWM2ENABLE=0;
u8 PWM3ENABLE=0;
u8 PWM4ENABLE=0;
u8 hc[100];
float pwm_fre[4]={0.01,0.01,0.01,0.01};

void my_board_init(void);
void my_system_config(void)
{
    ;
}
void delay_ms(u16 d_ms)
{
delay_cnt_goal=MY_PWM_FREQUENCY*d_ms/100000;
}
void my_adc_init(void)
{
     ADCENABLE=1;
}
void KEY_Init(void)
{
       KEYENABLE=1;
}
void LED_Init(void)
{
     LEDENABLE=1;
}
void OLED_Init(void)
{
     OLEDENABLE=1;
}
void my_pwm_init(u32 fsw,u8 HTIM_CHANNEL,u32 divide)
{
     if((HTIM_CHANNEL&0x01)==0x01)
     {
    PWM1ENABLE=1;
    pwm_fre[0]=1.0f/fsw;
     }
    if((HTIM_CHANNEL&0x02)==0x02)
    {
    PWM2ENABLE=1;
     pwm_fre[1]=1.0f/fsw;
    }
    if((HTIM_CHANNEL&0x04)==0x04)
    {
    PWM3ENABLE=1;
  pwm_fre[2]=1.0f/fsw;
    }
    if((HTIM_CHANNEL&0x08)==0x08)
    {
    PWM4ENABLE=1;
   pwm_fre[3]=1.0f/fsw;
    }

}
void my_pwm_update( float duty,u32 pwm_chennel)
{
    
    PWM_1[0]=PWM1ENABLE;
    PWM_2[0]=PWM2ENABLE;
    PWM_3[0]=PWM3ENABLE;
    PWM_4[0]=PWM4ENABLE;
    if(pwm_chennel==1)
    {
        PWM_1[1]=duty;
        PWM_1[2]= pwm_fre[0];
    
    }
    if(pwm_chennel==2)
    {
        PWM_2[1]=duty;
        PWM_2[2]= pwm_fre[1];
  
    }
    if(pwm_chennel==3)
    {
         PWM_3[1]=duty;
         PWM_3[2]= pwm_fre[2];

    }
    if(pwm_chennel==4)
    {
         PWM_4[1]=duty;
         PWM_4[2]= pwm_fre[3];
    }
}
void my_pwm_delay_update( float delay_scale,u32 pwm_chennel)
{
    PWM_1[0]=PWM1ENABLE;
    PWM_2[0]=PWM2ENABLE;
    PWM_3[0]=PWM3ENABLE;
    PWM_4[0]=PWM4ENABLE;
    if(pwm_chennel==1)
    {
        PWM_1[1]=0.5f;
        PWM_1[2]= pwm_fre[0];
        PWM_1[3]=delay_scale*pwm_fre[0];
    
    }
    if(pwm_chennel==2)
    {
        PWM_2[1]=0.5f;
        PWM_2[2]= pwm_fre[1];
        PWM_2[3]=delay_scale*pwm_fre[1];
  
    }
    if(pwm_chennel==3)
    {
         PWM_3[1]=0.5f;
         PWM_3[2]= pwm_fre[2];
         PWM_3[3]=delay_scale*pwm_fre[2];

    }
    if(pwm_chennel==4)
    {
         PWM_4[1]=0.5f;
         PWM_4[2]= pwm_fre[3];
         PWM_4[3]= delay_scale*pwm_fre[3];
    }
}
void my_pwm_fre_update( float frequent1,u32 pwm_chennel)
{
    PWM_1[0]=PWM1ENABLE;
    PWM_2[0]=PWM2ENABLE;
    PWM_3[0]=PWM3ENABLE;
    PWM_4[0]=PWM4ENABLE;
    if(pwm_chennel==1)
    {
        PWM_1[1]=0.5f;
        PWM_1[2]= 1.0f/frequent1;
        PWM_1[3]=0;
    }
    if(pwm_chennel==2)
    {
        PWM_2[1]=0.5f;
        PWM_2[2]= 1.0f/frequent1;
        PWM_2[3]=0;
    }
    if(pwm_chennel==3)
    {
         PWM_3[1]=0.5f;
         PWM_3[2]= 1.0f/frequent1;
         PWM_3[3]=0;
    }
    if(pwm_chennel==4)
    {
         PWM_4[1]=0.5f;
         PWM_4[2]= 1.0f/frequent1;
         PWM_4[3]=0;
    }
}


void Dac1_Init(void)
{
    
}
void PWM_ClearITPendingBit(void)
{
    IRQ_FLAG=1;
}
void OLED_Clear(void)
{
}
void OLED_ShowChar(char x,char y,char chr,char Char_Size)
{
}
void OLED_ShowNumf(char x,char y,float num,char len,char size)
{
    if(y==0)
    {
          *OLED1=num;
    }
    if(y==2)
    {
          *OLED2=num;
    }
    if(y==4)
    {
          *OLED3=num;
    }
    if(y==6)
    {
          *OLED4=num;
     }
}

u8 KEY_Scan(u8 mode)
{
    if(*KEY1==0)
        return 1;
    if(*KEY2==0)
        return 2;
    if(*KEY3==0)
        return 3;
       return 0;
}
u8 led_1_num=0;
u8 led_2_num=0;
u8 led_3_num=0;
  void led1_on(void)
  {
      LED1=1;
      led_1_num=1;
  }
 void led2_on(void)
  {
      LED2=1;
       led_2_num=1;
  }
 void led3_on(void)
  {
      LED3=1;
      led_3_num=1;
  }
 void  led1_off(void)
   {
      LED1=0;
       led_1_num=0;
  }
 void  led2_off(void)
    {
      LED2=0;
       led_2_num=0;
  }
 void  led3_off(void)
    {
      LED3=0;
      led_3_num=0;
  }
 void  led1_tog(void)
    {
      LED1=!led_1_num;
      led_1_num=!led_1_num;
  }
 void  led2_tog(void)
   {
      LED2=!led_2_num;
      led_2_num=!led_2_num;
  }
 void  led3_tog(void)  
 {
      LED3=!led_3_num;
      led_3_num=!led_3_num;
  }

/* Error handling
 * --------------
 *
 * You should use the following technique to report errors encountered within
 * an S-function:
 *
 *       ssSetErrorStatus(S,"Error encountered due to ...");
 *       return;
 *
 * Note that the 2nd argument to ssSetErrorStatus must be persistent memory.
 * It cannot be a local variable. For example the following will cause
 * unpredictable errors:
 *
 *      mdlOutputs()
 *      {
 *         char msg[256];         {ILLEGAL: to fix use "static char msg[256];"}
 *         sprintf(msg,"Error due to %s", string);
 *         ssSetErrorStatus(S,msg);
 *         return;
 *      }
 *
 */

/*====================*
 * S-function methods *
 *====================*/

/* Function: mdlInitializeSizes ===============================================
 * Abstract:
 *    The sizes information is used by Simulink to determine the S-function
 *    block's characteristics (number of inputs, outputs, states, etc.).
 */
static void mdlInitializeSizes(SimStruct *S)
{
    ssSetNumSFcnParams(S,2);  /* Number of expected parameters */
    if (ssGetNumSFcnParams(S) != ssGetSFcnParamsCount(S)) {
        /* Return if number of expected != number of actual parameters */
        return;
    }

    ssSetNumContStates(S, 0);
    ssSetNumDiscStates(S,0);

    if (!ssSetNumInputPorts(S, 13)) return;
    ssSetInputPortWidth(S, 0, 1);
    ssSetInputPortWidth(S, 1, 1);
    ssSetInputPortWidth(S, 2, 1);
    ssSetInputPortWidth(S, 3, 1);
    ssSetInputPortWidth(S, 4, 1);
    ssSetInputPortWidth(S, 5, 1);
    ssSetInputPortWidth(S, 6, 1);
    ssSetInputPortWidth(S, 7, 1);
    ssSetInputPortWidth(S, 8, 1);
    ssSetInputPortWidth(S, 9, 1);
    ssSetInputPortWidth(S, 10, 1);
    ssSetInputPortWidth(S, 11, 1);
    ssSetInputPortWidth(S, 12, 1);

    ssSetInputPortRequiredContiguous(S, 0, true); /*direct input signal access*/
    ssSetInputPortRequiredContiguous(S, 1, true); /*direct input signal access*/
    ssSetInputPortRequiredContiguous(S, 2, true); /*direct input signal access*/
    ssSetInputPortRequiredContiguous(S, 3, true); /*direct input signal access*/
    ssSetInputPortRequiredContiguous(S, 4, true); /*direct input signal access*/
    ssSetInputPortRequiredContiguous(S, 5, true); /*direct input signal access*/
    ssSetInputPortRequiredContiguous(S, 6, true); /*direct input signal access*/
    ssSetInputPortRequiredContiguous(S, 7, true); /*direct input signal access*/
    ssSetInputPortRequiredContiguous(S, 8, true); /*direct input signal access*/
    ssSetInputPortRequiredContiguous(S, 9, true); /*direct input signal access*/
    ssSetInputPortRequiredContiguous(S, 10, true); /*direct input signal access*/
    ssSetInputPortRequiredContiguous(S, 11, true); /*direct input signal access*/
    ssSetInputPortRequiredContiguous(S, 12, true); /*direct input signal access*/
    
    ssSetInputPortDirectFeedThrough(S, 0, 1);
    ssSetInputPortDirectFeedThrough(S, 1, 1);
    ssSetInputPortDirectFeedThrough(S, 2, 1);
    ssSetInputPortDirectFeedThrough(S, 3, 1);
    ssSetInputPortDirectFeedThrough(S, 4, 1);
    ssSetInputPortDirectFeedThrough(S, 5, 1);
    ssSetInputPortDirectFeedThrough(S, 6, 1);
    ssSetInputPortDirectFeedThrough(S, 7, 1);
    ssSetInputPortDirectFeedThrough(S, 8, 1);
    ssSetInputPortDirectFeedThrough(S, 9, 1);
    ssSetInputPortDirectFeedThrough(S, 10, 1);
    ssSetInputPortDirectFeedThrough(S, 11, 1);
    ssSetInputPortDirectFeedThrough(S, 12, 1);
    
    if (!ssSetNumOutputPorts(S, 11)) return;
    ssSetOutputPortWidth(S,0, 4);
    ssSetOutputPortWidth(S,1, 4);
    ssSetOutputPortWidth(S,2, 4);
    ssSetOutputPortWidth(S,3, 4); 
    ssSetOutputPortWidth(S,4, 1);  
    ssSetOutputPortWidth(S,5, 1);  
    ssSetOutputPortWidth(S,6, 1);  
    ssSetOutputPortWidth(S,7, 1);  
    ssSetOutputPortWidth(S,8, 1);  
    ssSetOutputPortWidth(S,9, 1);  
    ssSetOutputPortWidth(S,10, 1);  

   
    
    ssSetNumSampleTimes(S, 1);
    ssSetNumRWork(S, 0);
    ssSetNumIWork(S, 0);
    ssSetNumPWork(S, 0);
    ssSetNumModes(S, 0);
    ssSetNumNonsampledZCs(S, 0);

    /* Specify the sim state compliance to be same as a built-in block */
    ssSetSimStateCompliance(S, USE_DEFAULT_SIM_STATE);
      real_T *para1 = mxGetPr(ssGetSFcnParam(S,0));
        real_T *para2=mxGetPr(ssGetSFcnParam(S,1));
 ctrl_FREQUENTCY_DIV=*para2;
    MY_PWM_FREQUENCY=*para1;
    ssSetOptions(S, 0);
     my_board_init();
     delay_FLAG=1;
     delay_cnt=0;
}



/* Function: mdlInitializeSampleTimes =========================================
 * Abstract:
 *    This function is used to specify the sample time(s) for your
 *    S-function. You must register the same number of sample times as
 *    specified in ssSetNumSampleTimes.
 */
static void mdlInitializeSampleTimes(SimStruct *S)
{

    ssSetSampleTime(S, 0,1.0f/MY_PWM_FREQUENCY*ctrl_FREQUENTCY_DIV);
    ssSetOffsetTime(S, 0, 0.0);

}

#define MDL_INITIALIZE_CONDITIONS   /* Change to #undef to remove function */
#if defined(MDL_INITIALIZE_CONDITIONS)
  /* Function: mdlInitializeConditions ========================================
   * Abstract:
   *    In this function, you should initialize the continuous and discrete
   *    states for your S-function block.  The initial states are placed
   *    in the state vector, ssGetContStates(S) or ssGetRealDiscStates(S).
   *    You can also perform any other initialization activities that your
   *    S-function may require. Note, this routine will be called at the
   *    start of simulation and if it is present in an enabled subsystem
   *    configured to reset states, it will be call when the enabled subsystem
   *    restarts execution to reset the states.
   */
  static void mdlInitializeConditions(SimStruct *S)
  {
      
  }
#endif /* MDL_INITIALIZE_CONDITIONS */



#define MDL_START  /* Change to #undef to remove function */
#if defined(MDL_START) 
  /* Function: mdlStart =======================================================
   * Abstract:
   *    This function is called once at start of model execution. If you
   *    have states that should be initialized once, this is the place
   *    to do it.
   */
  static void mdlStart(SimStruct *S)
  {
  }
#endif /*  MDL_START */



/* Function: mdlOutputs =======================================================
 * Abstract:
 *    In this function, you compute the outputs of your S-function
 *    block.
 */




#define MDL_UPDATE  /* Change to #undef to remove function */
#if defined(MDL_UPDATE)
  /* Function: mdlUpdate ======================================================
   * Abstract:
   *    This function is called once for every major integration time step.
   *    Discrete states are typically updated here, but this function is useful
   *    for performing any tasks that should only take place once per
   *    integration step.
   */
  static void mdlUpdate(SimStruct *S, int_T tid)
  {
       
  }
#endif /* MDL_UPDATE */



#define MDL_DERIVATIVES  /* Change to #undef to remove function */
#if defined(MDL_DERIVATIVES)
  /* Function: mdlDerivatives =================================================
   * Abstract:
   *    In this function, you compute the S-function block's derivatives.
   *    The derivatives are placed in the derivative vector, ssGetdX(S).
   */
  static void mdlDerivatives(SimStruct *S)
  {
  }
#endif /* MDL_DERIVATIVES */



/* Function: mdlTerminate =====================================================
 * Abstract:
 *    In this function, you should perform any actions that are necessary
 *    at the termination of a simulation.  For example, if memory was
 *    allocated in mdlStart, this is the place to free it.
 */
static void mdlTerminate(SimStruct *S)
{
}


//abc坐标系向αβ坐标系变换
void abc_to_alpha_beta(abc_to_alpha_beta_struct *a)
{
a->alpha=(2*a->a-a->b-a->c)*0.3333f;
a->beta=(a->b-a->c)*0.577f;
}

//αβ坐标系向dq坐标系变换
void alpha_beta_to_dq(alpha_beta_to_dq_struct *a)
{
a->d=a->cosine*a->alpha+a->sine*a->beta;
a->q=a->sine*a->alpha-a->cosine*a->beta;
}



//dq坐标系向αβ坐标系变换
void dq_to_alpha_beta(dq_to_alpha_beta_struct *a)
{
a->alpha=a->cosine*a->d+a->sine*a->q;
a->beta=a->sine*a->d-a->cosine*a->q;
}




//前馈解耦控制
void feedforward_and_decoupling_control(feedforward_and_decoupling_control_struct *a,PI *pid_id,PI *pid_iq)
{
a->ud=-(float)IncPIDCal( pid_id, a->id, a->id_s)+a->wl*a->iq+a->ed;
a->uq=-(float)IncPIDCal( pid_iq, a->iq, 0)-a->wl*a->id;
}



//扇区判断
void sector(sector_struct *a)
{
a->N=0;
if(a->ubeta>=0.0f)
a->N++;
if(0.866f*a->ualpha-0.5f*a->ubeta>=0.0f)
a->N+=2;
if(-0.866f*a->ualpha-0.5f*a->ubeta>=0.0f)
a->N+=4;
if(a->N==7||a->N==0)
a->N=1;
}



//ABC时间的求取
void alpha_beta_to_A_B_C(alpha_beta_to_A_B_C_struct *a)
{
    a->Ts_d_udc=1.0f/a->udc;
    a->A=1.732f*a->ubeta*a->Ts_d_udc;
    a->B=(1.5*a->ualpha+0.866f*a->ubeta)*a->Ts_d_udc;
    a->C=(1.5f*a->ualpha-0.866f*a->ubeta)*a->Ts_d_udc;
}


//矢量控制
void FOC(FOC_struct *a)
{
switch(a->N)
{
case 1:
{
a->Ta=(a->Ts+a->C+a->B)*0.5f;
a->Tb=(a->Ts-a->C+a->B)*0.5f;
a->Tc=(a->Ts+a->C-a->B)*0.5f ;
break;
}
case 2:
{
a->Ta=(a->Ts-a->A+a->B)*0.5f;
a->Tb=(a->Ts+a->A-a->B)*0.5f;
a->Tc=(a->Ts-a->A-a->B)*0.5f;
break;
}
case 3:
{
a->Ta=(a->Ts+a->A+a->C)*0.5f;
a->Tb=(a->Ts+a->A-a->C)*0.5f;
a->Tc=(a->Ts-a->A-a->C)*0.5f;
break;
}
case 4:
{
a->Ta=(a->Ts+a->A+a->C)*0.5f;
a->Tb=(a->Ts+a->A-a->C)*0.5f;
a->Tc=(a->Ts-a->A-a->C)*0.5f;
break;
}
case 5:
{
a->Ta=(a->Ts-a->A+a->B)*0.5f;
a->Tb=(a->Ts+a->A-a->B)*0.5f;
a->Tc=(a->Ts-a->A-a->B)*0.5f;
break;
}
case 6:
{
a->Ta=(a->Ts+a->C+a->B)*0.5f;
a->Tb=(a->Ts-a->C+a->B)*0.5f;
a->Tc=(a->Ts+a->C-a->B)*0.5f;
break;
}
}
}










 void SPLL_1PH_SOGI_reset(SPLL_1PH_SOGI *spll_obj)
{
    spll_obj->u[0]=(float)(0.0);
    spll_obj->u[1]=(float)(0.0);
    spll_obj->u[2]=(float)(0.0);
    
    spll_obj->osg_u[0]=(float)(0.0);
    spll_obj->osg_u[1]=(float)(0.0);
    spll_obj->osg_u[2]=(float)(0.0);
    
    spll_obj->osg_qu[0]=(float)(0.0);
    spll_obj->osg_qu[1]=(float)(0.0);
    spll_obj->osg_qu[2]=(float)(0.0);
    
    spll_obj->u_Q[0]=(float)(0.0);
    spll_obj->u_Q[1]=(float)(0.0);
    
    spll_obj->u_D[0]=(float)(0.0);
    spll_obj->u_D[1]=(float)(0.0);
    
    spll_obj->ylf[0]=(float)(0.0);
    spll_obj->ylf[1]=(float)(0.0);
    
    spll_obj->fo=(float)(0.0);
    
    spll_obj->theta=(float)(0.0);
    
    spll_obj->sine=(float)(0.0);
    spll_obj->cosine=(float)(0.0);
}


 void SPLL_1PH_SOGI_coeff_calc(SPLL_1PH_SOGI *spll_obj)
{
    float osgx,osgy,temp, wn;
    wn= spll_obj->fn *(float) 2.0f * (float) 3.14159265f;
    spll_obj->osg_coeff.osg_k=(float)(0.5);
    osgx = (float)(2.0f*0.5f*wn*spll_obj->delta_t);
    spll_obj->osg_coeff.osg_x=(float)(osgx);
    osgy = (float)(wn*spll_obj->delta_t*wn*spll_obj->delta_t);
    spll_obj->osg_coeff.osg_y=(float)(osgy);
    temp = (float)1.0/(osgx+osgy+4.0f);
    spll_obj->osg_coeff.osg_b0=((float)osgx*temp);
    spll_obj->osg_coeff.osg_b2=((float)(-1.0f)*spll_obj->osg_coeff.osg_b0);
    spll_obj->osg_coeff.osg_a1=((float)(2.0f*(4.0f-osgy))*temp);
    spll_obj->osg_coeff.osg_a2=((float)(osgx-osgy-4)*temp);
    spll_obj->osg_coeff.osg_qb0=((float)(0.5f*osgy)*temp);
    spll_obj->osg_coeff.osg_qb1=(spll_obj->osg_coeff.osg_qb0*(float)(2.0));
    spll_obj->osg_coeff.osg_qb2=spll_obj->osg_coeff.osg_qb0;
}

void SPLL_1PH_SOGI_config(SPLL_1PH_SOGI *spll_obj,
                         float acFreq,
                         float isrFrequency,
                         float lpf_b0,
                         float lpf_b1)
{
    spll_obj->fn=acFreq;
    spll_obj->delta_t=((1.0f)/isrFrequency);

    SPLL_1PH_SOGI_coeff_calc(spll_obj);

    spll_obj->lpf_coeff.b0=lpf_b0;
    spll_obj->lpf_coeff.b1=lpf_b1;
}


 void SPLL_1PH_SOGI_run(SPLL_1PH_SOGI *spll_obj,
                                     float acValue)
{
    // Update the spll_obj->u[0] with the grid value
    spll_obj->u[0]=acValue;

    
    spll_obj->osg_u[0]=(spll_obj->osg_coeff.osg_b0*
                       (spll_obj->u[0]-spll_obj->u[2])) +
                       (spll_obj->osg_coeff.osg_a1*spll_obj->osg_u[1]) +
                       (spll_obj->osg_coeff.osg_a2*spll_obj->osg_u[2]);

    spll_obj->osg_u[2]=spll_obj->osg_u[1];
    spll_obj->osg_u[1]=spll_obj->osg_u[0];

    spll_obj->osg_qu[0]=(spll_obj->osg_coeff.osg_qb0*spll_obj->u[0]) +
                        (spll_obj->osg_coeff.osg_qb1*spll_obj->u[1]) +
                        (spll_obj->osg_coeff.osg_qb2*spll_obj->u[2]) +
                        (spll_obj->osg_coeff.osg_a1*spll_obj->osg_qu[1]) +
                        (spll_obj->osg_coeff.osg_a2*spll_obj->osg_qu[2]);

    spll_obj->osg_qu[2]=spll_obj->osg_qu[1];
    spll_obj->osg_qu[1]=spll_obj->osg_qu[0];

    spll_obj->u[2]=spll_obj->u[1];
    spll_obj->u[1]=spll_obj->u[0];

    
    
    spll_obj->u_Q[0]=(spll_obj->cosine*spll_obj->osg_u[0]) +
                     (spll_obj->sine*spll_obj->osg_qu[0]);
    spll_obj->u_D[0]=(spll_obj->cosine*spll_obj->osg_qu[0]) -
                     (spll_obj->sine*spll_obj->osg_u[0]);

   
    spll_obj->ylf[0]=spll_obj->ylf[1] +
                     (spll_obj->lpf_coeff.b0*spll_obj->u_Q[0]) +
                     (spll_obj->lpf_coeff.b1*spll_obj->u_Q[1]);
    spll_obj->ylf[1]=spll_obj->ylf[0];

    spll_obj->u_Q[1]=spll_obj->u_Q[0];

    spll_obj->fo=spll_obj->fn+spll_obj->ylf[0];

    spll_obj->theta=spll_obj->theta + (spll_obj->fo*spll_obj->delta_t)*
                       (float)(2.0f*3.1415926f);

    if(spll_obj->theta>(float)(2.0f*3.1415926f))
    {
        spll_obj->theta=spll_obj->theta - (float)(2.0f*3.1415926f);
    }


    spll_obj->sine=(float)sinf(spll_obj->theta);
    spll_obj->cosine=(float)cosf(spll_obj->theta);
}




  void POWER_MEAS_SINE_ANALYZER_reset(POWER_MEAS_SINE_ANALYZER *v)
{
    v->vRms=0;
    v->vAvg=0;
    v->vEma=0;
    v->acFreq=0;
    v->iRms=0;
    v->pRms=0;
    v->vaRms=0;
    v->powerFactor=0;
    v->zcd=0;
    v->vSum=0;
    v->vSqrSum=0;
    v->iSqrSum=0;
    v->pSum=0;
    v->vaSumMul=0;
    v->vNorm=0;
    v->iNorm=0;
    v->prevSign=0;
    v->currSign=0;
    v->nSamples=0;
    v->nSamplesMin = 0;
    v->nSamplesMax = 0;
    v->inverse_nSamples=0;
    v->sqrt_inverse_nSamples=0;
    v->pRmsSumMul=0;
    v->acFreqSum=0;
    v->acFreqAvg=0;
    v->jitterCount=0;
    v->emaFilterMultiplier=0;
}

//! \brief Configures the power measurment module
//! \param *v The POWER_MEAS_SINE_ANALYZER structure pointer
//! \param isrFrequency Frequency at which SPLL module is run
//! \param threshold Threshold value to avoid zero crossing issues
//! \param gridMaxFreq Max grid frequency
//! \param gridMinFreq Min grid frequency
//! \return None
//!
  void POWER_MEAS_SINE_ANALYZER_config(POWER_MEAS_SINE_ANALYZER *v,
                                                   float isrFrequency,
                                                   float threshold,
                                                   float gridMaxFreq,
                                                   float gridMinFreq)
{
    v->sampleFreq = (float)(isrFrequency);
    v->threshold = (float)(threshold);
    v->nSamplesMax=isrFrequency/gridMinFreq;
    v->nSamplesMin=isrFrequency/gridMaxFreq;
    v->emaFilterMultiplier=2.0f/isrFrequency;
}

//! \brief Perform calculations using the POWER_MEAS_SINE_ANALYZER module
//! \param *v The POWER_MEAS_SINE_ANALYZER structure pointer
//! \return None
//!
  void POWER_MEAS_SINE_ANALYZER_run(POWER_MEAS_SINE_ANALYZER *v)
{
    v->vNorm = fabsf(v->v);
    v->iNorm = fabsf(v->i);
    v->currSign = ( v->v > v->threshold) ? 1 : 0;
    v->nSamples++;
    v->vSum = v->vSum+v->vNorm;
    v->vSqrSum = v->vSqrSum+(v->vNorm*v->vNorm);
    v->vEma = v->vEma+(v->emaFilterMultiplier*(v->vNorm - v->vEma));
    v->iSqrSum = v->iSqrSum+(v->iNorm*v->iNorm);
    v->pSum = v->pSum+(v->i*v->v);
    v->zcd=0;

    if((v->prevSign != v->currSign) && (v->currSign == 1))
    {
        //
        // check if the nSamples are in the ball park of a real frequency
        // that can be on the grid, this is done by comparing the nSamples
        // with the max value and min value it can be for the 
        // AC Grid Connection these Max and Min are initialized by the 
        // user in the code
        //
        if(v->nSamplesMin < v->nSamples )
        {
            v->zcd=1;
            v->inverse_nSamples = (1.0f)/(v->nSamples);
            v->sqrt_inverse_nSamples = sqrtf(v->inverse_nSamples);
            v->vAvg = (v->vSum*v->inverse_nSamples);
            v->vRms = sqrtf(v->vSqrSum)*v->sqrt_inverse_nSamples;
            v->iRms = sqrtf(v->iSqrSum)*v->sqrt_inverse_nSamples;
            v->pRmsSumMul = v->pRmsSumMul + (v->pSum*v->inverse_nSamples);
            v->vaSumMul = v->vaSumMul + v->vRms*v->iRms;
            v->acFreq = (v->sampleFreq*v->inverse_nSamples);
            v->acFreqSum = v->acFreqSum + v->acFreq;

            v->slewPowerUpdate++;

            if(v->slewPowerUpdate >= 100)
            {
                v->slewPowerUpdate=0;
                v->pRms = (v->pRmsSumMul*(0.01f));
                v->pRmsSumMul = 0;
                v->vaRms = v->vaSumMul * (0.01f);
                v->vaSumMul = 0;
                v->powerFactor=v->pRms/v->vaRms;
                v->acFreqAvg=v->acFreqSum*0.01f;
                v->acFreqSum=0;
            }

            v->jitterCount=0;

            v->nSamples=0;
            v->vSum=0;
            v->vSqrSum=0;
            v->iSqrSum=0;
            v->pSum =0;
        }
        else
        {
            //
            // otherwise it may be jitter ignore this reading
            // but count the number of jitters you are getting
            // but do not count to infinity as then when the grid comes back
            // it will take too much time to wind down the jitter count
            //
            if(v->jitterCount<30)
            {
                v->jitterCount++;
            }
            v->nSamples=0;
        }
    }

    if(v->nSamples>v->nSamplesMax || v->jitterCount>20)
    {
        //
        // most certainly the AC voltage is not present
        //
        v->vRms = 0;
        v->vAvg = 0;
        v->vEma = 0;
        v->acFreq=0;
        v->iRms = 0;
        v->pRms = 0;
        v->vaRms =0;
        v->powerFactor=0;

        v->zcd=0;
        v->vSum=0;
        v->vSqrSum=0;
        v->iSqrSum=0;
        v->pSum=0;
        v->vaSumMul=0;
        v->pRmsSumMul = 0;
        v->acFreqAvg = 0;
        v->acFreqSum =0 ;
        v->nSamples=0;
        v->jitterCount=0;
    }

    v->prevSign = v->currSign;
}


//***************************************//
//***************************************//
//***************************************//
//***************************************//
//***************************************//
//***************************************//
//***************************************//
static void mdlOutputs(SimStruct *S, int_T tid)
{
    
     if(ADCENABLE==1)
     {
    SMYBOARD_ADC1= (const real_T*) ssGetInputPortSignal(S,0);
    SMYBOARD_ADC2= (const real_T*) ssGetInputPortSignal(S,1);
    SMYBOARD_ADC3= (const real_T*) ssGetInputPortSignal(S,2);
    SMYBOARD_ADC4= (const real_T*) ssGetInputPortSignal(S,3);
    SMYBOARD_ADC5= (const real_T*) ssGetInputPortSignal(S,4);
    SMYBOARD_ADC6= (const real_T*) ssGetInputPortSignal(S,5);
    SMYBOARD_ADC7= (const real_T*) ssGetInputPortSignal(S,6);
    SMYBOARD_ADC8= (const real_T*) ssGetInputPortSignal(S,7);
    SMYBOARD_ADC9= (const real_T*) ssGetInputPortSignal(S,8);
    SMYBOARD_ADC10= (const real_T*) ssGetInputPortSignal(S,9);
     }
     else
     {
    SMYBOARD_ADC1= (const real_T* )hc;
    SMYBOARD_ADC2= (const real_T* )hc;
    SMYBOARD_ADC3= (const real_T* )hc;
    SMYBOARD_ADC4= (const real_T* )hc;
    SMYBOARD_ADC5= (const real_T* )hc;
    SMYBOARD_ADC6= (const real_T* )hc;
    SMYBOARD_ADC7= (const real_T* )hc;
    SMYBOARD_ADC8= (const real_T* )hc;
    SMYBOARD_ADC9= (const real_T* )hc;
    SMYBOARD_ADC10=(const real_T* )hc;
     }
      if(KEYENABLE==1)
     {
    KEY1= (const real_T*) ssGetInputPortSignal(S,10);
    KEY2= (const real_T*) ssGetInputPortSignal(S,11);
    KEY3= (const real_T*) ssGetInputPortSignal(S,12);
      }
      else
      {
    KEY1= (const real_T* )hc;
    KEY2= (const real_T* )hc; 
    KEY3= (const real_T* )hc;
      }
    PWM_1  = ssGetOutputPortSignal(S,0);
    PWM_2  = ssGetOutputPortSignal(S,1);
    PWM_3  = ssGetOutputPortSignal(S,2);
    PWM_4  = ssGetOutputPortSignal(S,3);
      if(LEDENABLE==1)
     {
    SLED1   = ssGetOutputPortSignal(S,4);
    SLED2   = ssGetOutputPortSignal(S,5);
    SLED3   = ssGetOutputPortSignal(S,6);
      }
      else
      {
    SLED1   =  (real_T*) hc;
    SLED2   =  (real_T*) hc;
    SLED3   =  (real_T*) hc;

    
      }
       if(OLEDENABLE==1)
     {
    OLED1  = ssGetOutputPortSignal(S,7);
    OLED2  = ssGetOutputPortSignal(S,8);
    OLED3  = ssGetOutputPortSignal(S,9);
    OLED4  = ssGetOutputPortSignal(S,10);
       }
       else
       {
    OLED1  =  (real_T*) hc;
    OLED2  =  (real_T*) hc;
    OLED3  =  (real_T*) hc;
    OLED4  =  (real_T*) hc;
       } 
  if(delay_FLAG)
      {
      if( delay_cnt<delay_cnt_goal)
         delay_cnt++;
      else
          delay_FLAG=0;
       }
     else
     {
    if(IRQ_FLAG)
    {
      IRQ_FLAG=0;
     MY_IRQHandler();
    }
     if( delay_cnt<delay_cnt_goal)
         delay_cnt++;
     else
     {
         delay_cnt=0;
         main_circle_func();
     }  
     }
}

#ifdef  MATLAB_MEX_FILE    /* Is this file being compiled as a MEX-file? */
#include "simulink.c"      /* MEX-file interface mechanism */
#else
#include "cg_sfun.h"       /* Code generation registration function */
#endif
#endif