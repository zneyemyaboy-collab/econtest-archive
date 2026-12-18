#include "svpwm.h"
#include "math.h"
#define _PI 3.14159265359f
#define _PI_2 1.57079632679f
#define _PI_3 1.0471975512f
#define _SQRT3 1.73205080757f
#define _constrain(amt,low,high) ((amt)<(low)?(low):((amt)>(high)?(high):(amt)))
//宏定义实现的一个约束函数,用于限制一个值的范围。
//具体来说，该宏定义的名称为 _constrain，接受三个参数 amt、low 和 high，分别表示要限制的值、最小值和最大值。该宏定义的实现使用了三元运算符，根据 amt 是否小于 low 或大于 high，返回其中的最大或最小值，或者返回原值。
//换句话说，如果 amt 小于 low，则返回 low；如果 amt 大于 high，则返回 high；否则返回 amt。这样，_constrain(amt, low, high) 就会将 amt 约束在 [low, high] 的范围内。

// Clarke 变换
void clarke_transform(SVPWM* svpwm) 
{
    svpwm->I_alpha = svpwm->I_a;
    svpwm->I_beta = (svpwm->I_a + 2 * svpwm->I_b) / sqrtf(3.0f);
}
// 逆Clarke 变换
void inv_clarke_transform(SVPWM* svpwm) 
{
svpwm->t_a=svpwm->t_alpha+svpwm->Udc/2.0f;
svpwm->t_b=(svpwm->t_beta*sqrtf(3.0f)-svpwm->t_alpha)/2.0f+svpwm->Udc/2.0f;
svpwm->t_c=(svpwm->t_beta*sqrtf(3.0f)+svpwm->t_alpha)/(-2.0f)+svpwm->Udc/2.0f;
}
// Park 变换
void park_transform(SVPWM* svpwm, float theta) 
{
    float sin_theta = sinf(theta);
    float cos_theta = cosf(theta);
    svpwm->Id = svpwm->I_alpha * cos_theta + svpwm->I_beta * sin_theta;
    svpwm->Iq = -svpwm->I_alpha * sin_theta + svpwm->I_beta * cos_theta;
	
//	//因为测量值与真实值相反，所以取一次反
//    svpwm->Id = -svpwm->Id;
//    svpwm->Iq = -svpwm->Iq;	
}

// 逆 Park 变换
void inv_park_transform(SVPWM* svpwm, float theta ) 
{
    float sin_theta = sinf(theta);
    float cos_theta = cosf(theta);
    svpwm->t_alpha = svpwm->td * cos_theta - svpwm->tq * sin_theta;
    svpwm->t_beta  = svpwm->td * sin_theta + svpwm->tq * cos_theta;
}
void SVPWM_transform( SVPWM* svpwm,float theat)
{
  int sector = floorf(theat/_PI_3) + 1;//计算扇区号
  // calculate the duty cycles
  float T1 = _SQRT3 * sinf(sector * _PI_3 - theat) *sqrtf(svpwm->tq*svpwm->tq+svpwm->td*svpwm->td)/svpwm->Udc;
  float T2 = _SQRT3 * sinf(theat - (sector - 1.0) * _PI_3) *sqrtf(svpwm->tq*svpwm->tq+svpwm->td*svpwm->td)/svpwm->Udc;//TS=1
  float T0 = 1 - T1 - T2;

  float Ta, Tb, Tc;
  switch (sector)
  {
  case 1:
    Ta = T1 + T2 + T0 / 2.0f;
    Tb = T2 + T0 / 2.0f;
    Tc = T0 / 2.0f;
    break;
  case 2:
    Ta = T1 + T0 / 2.0f;
    Tb = T1 + T2 + T0 / 2.0f;
    Tc = T0 / 2.0f;
    break;
  case 3:
    Ta = T0 / 2;
    Tb = T1 + T2 + T0 / 2;
    Tc = T2 + T0 / 2;
    break;
  case 4:
    Ta = T0 / 2.0f;
    Tb = T1 + T0 / 2.0f;
    Tc = T1 + T2 + T0 / 2.0f;
    break;
  case 5:
    Ta = T2 + T0 / 2.0f;
    Tb = T0 / 2.0f;
    Tc = T1 + T2 + T0 / 2.0f;
    break;
  case 6:
    Ta = T1 + T2 + T0 / 2.0f;
    Tb = T0 / 2.0f;
    Tc = T1 + T0 / 2.0f;
    break;
  case 7:
    Ta = T1 + T2 + T0 / 2.0f;
    Tb = T0 / 2.0f;
    Tc = T1 + T0 / 2.0f;
    break;
  default:
    Ta = 0;
    Tb = 0;
    Tc = 0;
  }

  svpwm->t_a = Ta * svpwm->Udc;
  svpwm->t_b = Tb * svpwm->Udc;
  svpwm->t_c = Tc * svpwm->Udc;
	setSvpwm(svpwm);
}
void SVPWM_transform1( SVPWM* svpwm,float theta)
{
	
	float U_alpha = svpwm->td* cosf(theta) - svpwm->tq * sinf(theta);
	float U_beta = svpwm->td * sinf(theta) + svpwm->tq* cosf(theta);
	
  int sector = floorf(theta/_PI_3) + 1;//计算扇区号
//  // calculate the duty cycles
float T1,T2;

	    // 2. 计算矢量作用时间
	float X = _SQRT3 * (U_beta / svpwm->Udc);
	float Y = _SQRT3 / 2 * (_SQRT3 * U_alpha + U_beta) / svpwm->Udc;
	float Z = _SQRT3 / 2 * (-_SQRT3 * U_alpha + U_beta) / svpwm->Udc;
    
    switch (sector) {
        case 1: T1 = -Z; T2 = X; break;
        case 2: T1 = Y;  T2 = Z; break;
        case 3: T1 = X;  T2 = -Y; break;
        case 4: T1 = Z; T2 = -X; break;
        case 5: T1 = -Y;  T2 = -Z; break;
        case 6: T1 = -X; T2 = Y; break;
        default: T1 = 0;T2 = 0; // 无效扇区
		}
    
	float T0=1-T1-T2;
  float Ta, Tb, Tc;
  switch (sector)
  {
  case 1:
    Ta = T1 + T2 + T0 / 2.0f;
    Tb = T2 + T0 / 2.0f;
    Tc = T0 / 2.0f;
    break;
  case 2:
    Ta = T1 + T0 / 2.0f;
    Tb = T1 + T2 + T0 / 2.0f;
    Tc = T0 / 2.0f;
    break;
  case 3:
    Ta = T0 / 2;
    Tb = T1 + T2 + T0 / 2;
    Tc = T2 + T0 / 2;
    break;
  case 4:
    Ta = T0 / 2.0f;
    Tb = T1 + T0 / 2.0f;
    Tc = T1 + T2 + T0 / 2.0f;
    break;
  case 5:
    Ta = T2 + T0 / 2.0f;
    Tb = T0 / 2.0f;
    Tc = T1 + T2 + T0 / 2.0f;
    break;
  case 6:
    Ta = T1 + T2 + T0 / 2.0f;
    Tb = T0 / 2.0f;
    Tc = T1 + T0 / 2.0f;
    break;
  case 7:
    Ta = T1 + T2 + T0 / 2.0f;
    Tb = T0 / 2.0f;
    Tc = T1 + T0 / 2.0f;
    break;
  default:
    Ta = 0;
    Tb = 0;
    Tc = 0;
  }

  svpwm->t_a = Ta * svpwm->Udc;
  svpwm->t_b = Tb * svpwm->Udc;
  svpwm->t_c = Tc * svpwm->Udc;
	setSvpwm1(svpwm);
}
void setSvpwm(SVPWM* svpwm) {
	float a,b,c;
  svpwm->t_a = _constrain(svpwm->t_a, svpwm->Udc*0, svpwm->Udc*1);
  svpwm->t_b = _constrain(svpwm->t_b, svpwm->Udc*0, svpwm->Udc*1);
  svpwm->t_c = _constrain(svpwm->t_c, svpwm->Udc*0, svpwm->Udc*1);
	TIM1->CCR1 =(1-svpwm->t_a/svpwm->Udc)*Mid_Value*2;
	TIM1->CCR2 =(1-svpwm->t_b/svpwm->Udc)*Mid_Value*2;
	TIM1->CCR3 =(1-svpwm->t_c/svpwm->Udc)*Mid_Value*2;
}
void setSvpwm1(SVPWM* svpwm) {
	float a,b,c;
  svpwm->t_a = _constrain(svpwm->t_a, svpwm->Udc*0, svpwm->Udc*1);
  svpwm->t_b = _constrain(svpwm->t_b, svpwm->Udc*0, svpwm->Udc*1);
  svpwm->t_c = _constrain(svpwm->t_c, svpwm->Udc*0, svpwm->Udc*1);
	TIM8->CCR1 =(1-svpwm->t_a/svpwm->Udc)*Mid_Value*2;
	TIM8->CCR2 =(1-svpwm->t_b/svpwm->Udc)*Mid_Value*2;
	TIM8->CCR3 =(1-svpwm->t_c/svpwm->Udc)*Mid_Value*2;
}