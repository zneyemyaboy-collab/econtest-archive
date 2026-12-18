#include "svpwm.h"


float32_t sin_table[TRIG_TABLE_SIZE];
float32_t cos_table[TRIG_TABLE_SIZE];

// 初始化三角函数表
void init_trig_tables() 
{
    for(int i=0; i<TRIG_TABLE_SIZE; i++) 
    {
        float32_t angle = i * 2 * PI / TRIG_TABLE_SIZE;
        sin_table[i] = arm_sin_f32(angle);
        cos_table[i] = arm_cos_f32(angle);
    }
}

// 使用索引直接获取三角函数值
inline void get_trig_values_by_index(uint16_t index, float32_t* sin_val, float32_t* cos_val) 
{
    if(index >= TRIG_TABLE_SIZE) 
        index %= TRIG_TABLE_SIZE;
    
    *sin_val = sin_table[index];
    *cos_val = cos_table[index];
}
/**
 * @brief abc 坐标系到 αβ0 坐标系的恒幅值变换
 * @param ua, ub, uc: abc 坐标系的输入量
 * @param v_alpha, v_beta, v0: αβ0 坐标系的输出量（通过指针返回）
 */
void clarke_transform(float32_t ua, float32_t ub, float32_t uc, float32_t *v_alpha, float32_t *v_beta) 
{
    *v_alpha = (2.0 / 3.0) * (ua - 0.5 * ub - 0.5 * uc);
    *v_beta  = (2.0 / 3.0) * ( SQRT3_2 * ub - SQRT3_2 * uc );
}
/**
 * @brief αβ 坐标系到 abc 坐标系的恒幅值反变换
 * @param v_alpha, v_beta: αβ 坐标系的输入量
 * @param ua, ub, uc: abc 坐标系的输出量（通过指针返回）
 */
void inverse_clarke_transform(float32_t v_alpha, float32_t v_beta,float32_t *ua, float32_t *ub, float32_t *uc) 
{
    *ua = v_alpha;
    *ub = (-0.5) * v_alpha + SQRT3_2 * v_beta;
    *uc = (-0.5) * v_alpha - SQRT3_2 * v_beta;
}
/**
 * @brief Park 变换（αβ0 → dq0）
 * @param v_alpha, v_beta : αβ 坐标系输入
 * @param theta_idx: 角度下标（0-400《=》0-2π）
 * @param v_d, v_q: d ,q坐标系输出（指针返回）
 */
void park_transform(float32_t v_alpha, float32_t v_beta, uint16_t theta_idx, 
                    float32_t *v_d, float32_t *v_q) 
{
    float32_t sin_theta, cos_theta;
    get_trig_values_by_index(theta_idx, &sin_theta, &cos_theta);
    
    *v_d = v_alpha * cos_theta + v_beta * sin_theta;
    *v_q = -v_alpha * sin_theta + v_beta * cos_theta;
}

/**
 * @brief 反 Park 变换（dq → αβ）
 * @param v_d, v_q: dq 坐标系输入
 * @param theta_idx: 角度下标（0-400《=》0-2π）
 * @param v_alpha, v_beta, v0_out: αβ0 坐标系输出（指针返回）
 */
void inverse_park_transform(float32_t v_d, float32_t v_q, uint16_t theta_idx, 
                           float32_t *v_alpha, float32_t *v_beta)
{
    float32_t sin_theta, cos_theta;
    get_trig_values_by_index(theta_idx, &sin_theta, &cos_theta);
    
    *v_alpha = v_d * cos_theta - v_q * sin_theta;
    *v_beta = v_d * sin_theta + v_q * cos_theta;
}


// 复合变换函数
void transform(float32_t current_a, float32_t current_b, float32_t current_c, 
               uint16_t theta_idx, float32_t *current_Iq, float32_t *current_Id)
{
    float32_t I_alpha, I_beta;
    clarke_transform(current_a, current_b, current_c, &I_alpha, &I_beta);
    park_transform(I_alpha, I_beta, theta_idx, current_Iq, current_Id);
}



void svpwm(float32_t Ud, float32_t Uq, uint16_t theta_idx,float32_t Udc,SVPWM_T *svpwm)
{
	  // step-1: 设置象限电压值
	  float32_t v_alpha,v_beta;
	  float32_t Va,Vb,Vc;
	  inverse_park_transform(Ud,Uq,theta_idx,&v_alpha,&v_beta);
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
}