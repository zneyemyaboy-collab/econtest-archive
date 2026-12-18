#include "svpwm.h"

extern float zero_electric_angle;
extern float zero_electric_angle2;
 
int pole_pairs=7;
float shaft_angle;
int dir;

/**
 * @brief abc 坐标系到 αβ0 坐标系的恒幅值变换
 * @param ua, ub, uc: abc 坐标系的输入量
 * @param v_alpha, v_beta, v0: αβ0 坐标系的输出量（通过指针返回）
 */
void clarke_transform(float32_t ua, float32_t ub, float32_t uc, float32_t *v_alpha, float32_t *v_beta) 
{
    // 恒幅值变换系数
    *v_alpha = ua;
    *v_beta  = (ua + 2.0f * ub) * ONE_BY_SQRT3;  // 1/√3
}

/**
 * @brief αβ0 坐标系到 abc 坐标系的恒幅值反变换
 * @param v_alpha, v_beta, v0: αβ0 坐标系的输入量
 * @param ua, ub, uc: abc 坐标系的输出量（通过指针返回）
 */
void inverse_clarke_transform(float32_t v_alpha, float32_t v_beta, float32_t *ua, float32_t *ub, float32_t *uc) 
{
    *ua = v_alpha;
    *ub = -0.5f * v_alpha + SQRT3_2 * v_beta;  // √3/2
    *uc = -0.5f * v_alpha - SQRT3_2 * v_beta;
}

/**
 * @brief Park 变换（αβ0 → dq0）
 * @param v_alpha, v_beta, v0: αβ0 坐标系输入
 * @param theta: 电角度（ωt，弧度）
 * @param v_d, v_q, v0_out: dq0 坐标系输出（指针返回）
 */
void park_transform(float32_t v_alpha, float32_t v_beta, float32_t theta,float32_t *v_d, float32_t *v_q) 
{
    *v_d = v_alpha * arm_cos_f32(theta) + v_beta * arm_sin_f32(theta);
    *v_q = -v_alpha * arm_sin_f32(theta) + v_beta * arm_cos_f32(theta);
}

/**
 * @brief 反 Park 变换（dq0 → αβ0）
 * @param v_d, v_q, v0: dq0 坐标系输入
 * @param theta: 电角度（ωt，弧度）
 * @param v_alpha, v_beta, v0_out: αβ0 坐标系输出（指针返回）
 */
void inverse_park_transform(float32_t v_d, float32_t v_q, float32_t theta, float32_t *v_alpha, float32_t *v_beta)
{
    *v_alpha = v_d * arm_cos_f32(theta) - v_q * arm_sin_f32(theta);
    *v_beta = v_d * arm_sin_f32(theta) + v_q * arm_cos_f32(theta);
}

void transform(float32_t current_a, float32_t current_b,float32_t current_c, float32_t theta,float32_t *current_Id,float32_t *current_Iq)
{
	float32_t I_alpha,I_beta;
	clarke_transform(current_a,current_b,current_c,&I_alpha,&I_beta);
	park_transform(I_alpha,I_beta,theta,current_Id,current_Iq);
}

/**
 * @brief 空间矢量脉宽调制(SVPWM)计算函数
 * @details 将dq坐标系下的电压转换为三相PWM占空比，实现FOC控制
 * 
 * @param Ud d轴电压分量 (V) - 磁场定向控制中通常设为0
 * @param Uq q轴电压分量 (V) - 转矩分量，控制电机转矩和转速
 * @param Theta 电角度 (弧度) - 转子位置电角度
 * @param Udc 直流母线电压 (V) - 用于电压归一化
 * @param svpwm 输出参数 - SVPWM计算结果结构体
 * 
 * @note 算法流程：
 *       1. 转向处理：Uq为负时角度偏移180度，保持Uq为正
 *       2. 反Park变换：dq坐标系 → αβ坐标系
 *       3. 反Clark变换：αβ坐标系 → 三相静止坐标系  
 *       4. 电压归一化：除以直流母线电压
 *       5. 扇区判断：根据三相电压符号确定所在扇区
 *       6. 时间计算：计算各基本矢量作用时间
 *       7. PWM输出：更新定时器比较寄存器值
 * 
 * @warning 8499为PWM周期值对应系数，需根据实际PWM频率调整
 */
void svpwm(float32_t Ud, float32_t Uq, float32_t Theta,float32_t Udc,SVPWM_T *svpwm)
{	
	if (Uq <0 )
	{
	  Theta+=PI;
	  Uq=fabs(Uq);
	}
	  // step-1: 设置象限电压值
	  float32_t v_alpha,v_beta;
	  float32_t Va,Vb,Vc;
		
	  inverse_park_transform(Ud,Uq,Theta,&v_alpha,&v_beta);
	
	  inverse_clarke_transform(v_alpha,v_beta,&Va,&Vb,&Vc);
	
	  Va/=Udc;
	  Vb/=Udc;
	  Vc/=Udc;
	
	float32_t sum;
    float32_t k_svpwm;
    float32_t Ts = 1.0f;        // SVPWM的采样周期

    // step2：扇区判断
    // 根据u1、u2和u3的正负情况确定所处的扇区
    svpwm->sector = (Va > 0.0f) + ((Vb > 0.0f) << 1) + ((Vc > 0.0f) << 2); // N=4*C+2*B+A
 
    // step3:计算基本矢量电压作用时间（占空比）
    // 根据扇区的不同，计算对应的t_a、t_b和t_c的值，表示生成的三相电压的时间
    switch (svpwm->sector)
    {
        case 5:
            // 扇区5
            svpwm->t4 = Vc;
            svpwm->t6 = Va;
            sum = svpwm->t4 + svpwm->t6;
            if (sum > Ts)
            {
                k_svpwm = Ts / sum; //
                svpwm->t4 = k_svpwm * svpwm->t4;
                svpwm->t6 = k_svpwm * svpwm->t6;
            }
            svpwm->t7 = (Ts - svpwm->t4 - svpwm->t6) / 2;
            svpwm->ta = svpwm->t4 + svpwm->t6 + svpwm->t7;
            svpwm->tb = svpwm->t6 + svpwm->t7;
            svpwm->tc = svpwm->t7;
            break;
            
        case 1:
            // 扇区1
            svpwm->t2 = -Vc;
            svpwm->t6 = -Vb;
            sum = svpwm->t2 + svpwm->t6;
            if (sum > Ts)
            {
                k_svpwm = Ts / sum; // 计算缩放系数
                svpwm->t2 = k_svpwm * svpwm->t2;
                svpwm->t6 = k_svpwm * svpwm->t6;
            }
            svpwm->t7 = (Ts - svpwm->t2 - svpwm->t6) / 2;
            svpwm->ta = svpwm->t6 + svpwm->t7;
            svpwm->tb = svpwm->t2 + svpwm->t6 + svpwm->t7;
            svpwm->tc = svpwm->t7;
            break; 

        case 3:
            // 扇区3
            svpwm->t2 = Va;
            svpwm->t3 = Vb;
            sum = svpwm->t2 + svpwm->t3;
            if (sum > Ts)
            {
                k_svpwm = Ts / sum; //
                svpwm->t2 = k_svpwm * svpwm->t2;
                svpwm->t3 = k_svpwm * svpwm->t3;
            }
            svpwm->t7 = (Ts - svpwm->t2 - svpwm->t3) / 2;
            svpwm->ta = svpwm->t7;
            svpwm->tb = svpwm->t2 + svpwm->t3 + svpwm->t7;
            svpwm->tc = svpwm->t3 + svpwm->t7;    
            break;
 
        case 2:
            // 扇区2
            svpwm->t1 = -Va;
            svpwm->t3 = -Vc;
            sum = svpwm->t1 + svpwm->t3;
            if (sum > Ts)
            {
                k_svpwm = Ts / sum; 
                svpwm->t1 = k_svpwm * svpwm->t1;
                svpwm->t3 = k_svpwm * svpwm->t3;
            }
            svpwm->t7 = (Ts - svpwm->t1 - svpwm->t3) / 2;
            svpwm->ta = svpwm->t7;
            svpwm->tb = svpwm->t3 + svpwm->t7;
            svpwm->tc = svpwm->t1 + svpwm->t3 + svpwm->t7;    
            break;
 
        case 6:
            // 扇区6
            svpwm->t1 = Vb;
            svpwm->t5 = Vc;
            sum = svpwm->t1 + svpwm->t5;
            if (sum > Ts)
            {
                k_svpwm = Ts / sum; // 
                svpwm->t1 = k_svpwm * svpwm->t1;
                svpwm->t5 = k_svpwm * svpwm->t5;
            }
            svpwm->t7 = (Ts - svpwm->t1 - svpwm->t5) / 2;
            svpwm->ta = svpwm->t5 + svpwm->t7;
            svpwm->tb = svpwm->t7;
            svpwm->tc = svpwm->t1 + svpwm->t5 + svpwm->t7;
            break;
 
        case 4:
            // 扇区4
            svpwm->t4 = -Vb;
            svpwm->t5 = -Va;
            sum = svpwm->t4 + svpwm->t5;
            if (sum > Ts)
            {
                k_svpwm = Ts / sum; // 
                svpwm->t4 = k_svpwm * svpwm->t4;
                svpwm->t5 = k_svpwm * svpwm->t5;
            }
            svpwm->t7 = (Ts - svpwm->t4 - svpwm->t5) / 2;
            svpwm->ta = svpwm->t4 + svpwm->t5 + svpwm->t7;
            svpwm->tb = svpwm->t7;
            svpwm->tc = svpwm->t5 + svpwm->t7;    
            break;
 
        default:
            break;
    }
	if (fabsf(Ud) < 0.001f && fabsf(Uq) < 0.001f) 
	{
//		TIM1->CCR1 = 0;
//		TIM1->CCR2 = 0;
//		TIM1->CCR3 = 0;
		
//		TIM8->CCR1 = 0;
//		TIM8->CCR2 = 0;
//		TIM8->CCR3 = 0;
		
		HRTIM1->sTimerxRegs[HRTIM_TIMERINDEX_TIMER_B].CMP1xR=0;
		HRTIM1->sTimerxRegs[HRTIM_TIMERINDEX_TIMER_E].CMP1xR=0;
		HRTIM1->sTimerxRegs[HRTIM_TIMERINDEX_TIMER_F].CMP1xR=0;
	}
	else 
	{
//		TIM1->CCR1 = svpwm->ta*8499;	
//		TIM1->CCR2 = svpwm->tb*8499;		
//		TIM1->CCR3 = svpwm->tc*8499;
		
//		TIM8->CCR1 = svpwm->ta*8499;
//		TIM8->CCR2 = svpwm->tb*8499;
//		TIM8->CCR3 = svpwm->tc*8499;

		HRTIM1->sTimerxRegs[HRTIM_TIMERINDEX_TIMER_B].CMP1xR = svpwm->ta*34000;
		HRTIM1->sTimerxRegs[HRTIM_TIMERINDEX_TIMER_E].CMP1xR = svpwm->tb*34000;
		HRTIM1->sTimerxRegs[HRTIM_TIMERINDEX_TIMER_F].CMP1xR = svpwm->tc*34000;
	}
}

void svpwm_current(float32_t Id_target, float32_t Iq_target, float32_t Ia, float32_t Ib, float32_t Theta, float32_t Udc, SVPWM_T *svpwm, PID_CONTROLLER *PI_d, PID_CONTROLLER *PI_q)
{	
	float32_t v_alpha,v_beta;
	float32_t Va,Vb,Vc;
	float32_t Ud,Uq;
	float32_t Id_filtered, Iq_filtered;
	float32_t Ic = - Ia - Ib;
	
	// 1. Clark变换 + Park变换：输入三相电流,输出Id,Iq
	transform(Ia,Ib,Ic,Theta,&PI_d->Id_Current,&PI_q->Iq_Current);
	
	// 2. 低通滤波
	Iq_filtered = low_pass_filter(PI_q->Iq_Current, &PI_q->Iq_filtered, PI_q->filter_alpha);
    Id_filtered = low_pass_filter(PI_d->Id_Current, &PI_d->Id_filtered, PI_d->filter_alpha);
    
    // 3. PI控制
    Uq = pid_controller(PI_q, Iq_target, Iq_filtered);
    Ud = pid_controller(PI_d, Id_target, Id_filtered);
    
    // 4. 圆形电压限幅
	float32_t voltage_magnitude = sqrtf(Ud*Ud + Uq*Uq);
	if (voltage_magnitude > 12.0f) 
	{
		float32_t scale = 12.0f / voltage_magnitude;
		Ud *= scale;
		Uq *= scale;
	}

	  inverse_park_transform(Ud,Uq,Theta,&v_alpha,&v_beta);//输入Ud,Uq;输出V_alpha,V_beta
	
	  inverse_clarke_transform(v_alpha,v_beta,&Va,&Vb,&Vc);//输入V_alpha,V_beta;输出三相电压
	
	  Va/=Udc;
	  Vb/=Udc;
	  Vc/=Udc;
	
	float32_t sum;
    float32_t k_svpwm;
    float32_t Ts = 1.0f;        // SVPWM的采样周期

    // step2：扇区判断
    // 根据u1、u2和u3的正负情况确定所处的扇区
    svpwm->sector = (Va > 0.0f) + ((Vb > 0.0f) << 1) + ((Vc > 0.0f) << 2); // N=4*C+2*B+A
 
    // step3:计算基本矢量电压作用时间（占空比）
    // 根据扇区的不同，计算对应的t_a、t_b和t_c的值，表示生成的三相电压的时间
    switch (svpwm->sector)
    {
        case 5:
            // 扇区5
            svpwm->t4 = Vc;
            svpwm->t6 = Va;
            sum = svpwm->t4 + svpwm->t6;
            if (sum > Ts)
            {
                k_svpwm = Ts / sum; 
                svpwm->t4 = k_svpwm * svpwm->t4;
                svpwm->t6 = k_svpwm * svpwm->t6;
            }
            svpwm->t7 = (Ts - svpwm->t4 - svpwm->t6) / 2;
            svpwm->ta = svpwm->t4 + svpwm->t6 + svpwm->t7;
            svpwm->tb = svpwm->t6 + svpwm->t7;
            svpwm->tc = svpwm->t7;
            break;
            
        case 1:
            // 扇区1
            svpwm->t2 = -Vc;
            svpwm->t6 = -Vb;
            sum = svpwm->t2 + svpwm->t6;
            if (sum > Ts)
            {
                k_svpwm = Ts / sum; // 计算缩放系数
                svpwm->t2 = k_svpwm * svpwm->t2;
                svpwm->t6 = k_svpwm * svpwm->t6;
            }
            svpwm->t7 = (Ts - svpwm->t2 - svpwm->t6) / 2;
            svpwm->ta = svpwm->t6 + svpwm->t7;
            svpwm->tb = svpwm->t2 + svpwm->t6 + svpwm->t7;
            svpwm->tc = svpwm->t7;
            break; 

        case 3:
            // 扇区3
            svpwm->t2 = Va;
            svpwm->t3 = Vb;
            sum = svpwm->t2 + svpwm->t3;
            if (sum > Ts)
            {
                k_svpwm = Ts / sum; //
                svpwm->t2 = k_svpwm * svpwm->t2;
                svpwm->t3 = k_svpwm * svpwm->t3;
            }
            svpwm->t7 = (Ts - svpwm->t2 - svpwm->t3) / 2;
            svpwm->ta = svpwm->t7;
            svpwm->tb = svpwm->t2 + svpwm->t3 + svpwm->t7;
            svpwm->tc = svpwm->t3 + svpwm->t7;    
            break;
 
        case 2:
            // 扇区2
            svpwm->t1 = -Va;
            svpwm->t3 = -Vc;
            sum = svpwm->t1 + svpwm->t3;
            if (sum > Ts)
            {
                k_svpwm = Ts / sum; 
                svpwm->t1 = k_svpwm * svpwm->t1;
                svpwm->t3 = k_svpwm * svpwm->t3;
            }
            svpwm->t7 = (Ts - svpwm->t1 - svpwm->t3) / 2;
            svpwm->ta = svpwm->t7;
            svpwm->tb = svpwm->t3 + svpwm->t7;
            svpwm->tc = svpwm->t1 + svpwm->t3 + svpwm->t7;    
            break;
 
        case 6:
            // 扇区6
            svpwm->t1 = Vb;
            svpwm->t5 = Vc;
            sum = svpwm->t1 + svpwm->t5;
            if (sum > Ts)
            {
                k_svpwm = Ts / sum; // 
                svpwm->t1 = k_svpwm * svpwm->t1;
                svpwm->t5 = k_svpwm * svpwm->t5;
            }
            svpwm->t7 = (Ts - svpwm->t1 - svpwm->t5) / 2;
            svpwm->ta = svpwm->t5 + svpwm->t7;
            svpwm->tb = svpwm->t7;
            svpwm->tc = svpwm->t1 + svpwm->t5 + svpwm->t7;
            break;
 
        case 4:
            // 扇区4
            svpwm->t4 = -Vb;
            svpwm->t5 = -Va;
            sum = svpwm->t4 + svpwm->t5;
            if (sum > Ts)
            {
                k_svpwm = Ts / sum; // 
                svpwm->t4 = k_svpwm * svpwm->t4;
                svpwm->t5 = k_svpwm * svpwm->t5;
            }
            svpwm->t7 = (Ts - svpwm->t4 - svpwm->t5) / 2;
            svpwm->ta = svpwm->t4 + svpwm->t5 + svpwm->t7;
            svpwm->tb = svpwm->t7;
            svpwm->tc = svpwm->t5 + svpwm->t7;    
            break;
 
        default:
            break;
    }
	if (fabsf(Iq_target) < 0.001f && fabsf(Id_target) < 0.001f)
	{
//		TIM1->CCR1 = 0;
//		TIM1->CCR2 = 0;
//		TIM1->CCR3 = 0;
		
//		TIM8->CCR1 = 0;
//		TIM8->CCR2 = 0;
//		TIM8->CCR3 = 0;
		
		HRTIM1->sTimerxRegs[HRTIM_TIMERINDEX_TIMER_B].CMP1xR=0;
		HRTIM1->sTimerxRegs[HRTIM_TIMERINDEX_TIMER_E].CMP1xR=0;
		HRTIM1->sTimerxRegs[HRTIM_TIMERINDEX_TIMER_F].CMP1xR=0;
	}
	else 
	{
//		TIM1->CCR1 = svpwm->ta*8499;	
//		TIM1->CCR2 = svpwm->tb*8499;		
//		TIM1->CCR3 = svpwm->tc*8499;
		
//		TIM8->CCR1 = svpwm->ta*8499;
//		TIM8->CCR2 = svpwm->tb*8499;
//		TIM8->CCR3 = svpwm->tc*8499;

		HRTIM1->sTimerxRegs[HRTIM_TIMERINDEX_TIMER_B].CMP1xR = svpwm->ta*34000;
		HRTIM1->sTimerxRegs[HRTIM_TIMERINDEX_TIMER_E].CMP1xR = svpwm->tb*34000;
		HRTIM1->sTimerxRegs[HRTIM_TIMERINDEX_TIMER_F].CMP1xR = svpwm->tc*34000;
	}
}

/**
 * @brief 角度限幅函数
 * @details 三目运算符。格式：condition ? expr1 : expr2
 * 其中，condition 是要求值的条件表达式，如果条件成立，则返回 expr1 的值，否则返回 expr2 的值。
 * 可以将三目运算符视为 if-else 语句的简化形式。
 * fmod 函数的余数的符号与除数相同。因此，当 angle 的值为负数时，余数的符号将与 _2M_PI 的符号相反。
 * 也就是说，如果 angle 的值小于 0 且 _2M_PI 的值为正数，则 fmod(angle, _2M_PI) 的余数将为负数。
 * 例如，当 angle 的值为 -M_PI/2，_2M_PI 的值为 2M_PI 时，fmod(angle, _2M_PI) 将返回一个负数。
 * 在这种情况下，可以通过将负数的余数加上 _2M_PI 来将角度归一化到 [0, 2M_PI] 的范围内，以确保角度的值始终为正数。
 * @param angle:角度
 */
float _normalizeAngle(float angle)
{
  float a = fmod(angle, value_2pi);   //取余运算可以用于归一化，列出特殊值例子算便知
  return a >= 0 ? a : (a + value_2pi);
}

/**
 * @brief 计算电角度
 * @details 将机械角度转换为电角度，考虑电机极对数和转向
 * 
 * @param shaft_angle 机械角度 (弧度)，范围 [0, 2π]
 * @param pole_pairs 电机极对数
 * @return float 电角度 (弧度)，范围 [0, 2π]
 * 
 * @note 电角度 = 机械角度 × 极对数 × 转向 - 零点偏移
 *       电角度用于Park变换和反Park变换，是FOC算法的核心参数
 * 
 * @example
 *   // 对于11极对数的电机，机械转1圈，电角度转11圈
 *   float elec_angle = _electricalAngle(mech_angle, 11);
 */
float _electricalAngle(float shaft_angle, int pole_pairs) 
{
  return _normalizeAngle(((float)(dir * pole_pairs)*shaft_angle)-zero_electric_angle);
}

float _electricalAngle2(float shaft_angle, int pole_pairs) 
{
  return _normalizeAngle(((float)(dir * pole_pairs)*shaft_angle)-zero_electric_angle2);
}
