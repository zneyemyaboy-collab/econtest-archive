#include "PLL.h"

#define PI 3.14159265358979323846f
#define TWO_PI (2.0f * PI)
#define SQRT3 1.73205080757f

// PFC初始化
void PFC_Init(PFC_State* PFC) {
    // 设置PID参数  这个是锁相的对q轴pi为0进行处理的值
    PFC->Kp = 0.05;
    PFC->Ki = 0.001;
    PFC->output_max = 2000.0f; // 根据实际调整
    PFC->output_min = -2000.0f;
    
}
// Clark变换
void ClarkTransform_U(PFC_State* PFC) 
{ 
        PFC->Ualpha = (2.0f/3.0f) * (PFC->Ua - 0.5f * PFC->Ub - 0.5f * PFC->Uc);
        PFC->Ubete = (2.0f/3.0f) * (SQRT3/2.0f * (PFC->Ub - PFC->Uc));   
}

// Park变换
void ParkTransform_U(PFC_State* PFC) 
{
    PFC->Ud =  PFC->Ualpha * PFC->cos_theta + PFC->Ubete * PFC->sin_theta;
    PFC->Uq = -PFC->Ualpha * PFC->sin_theta + PFC->Ubete * PFC->cos_theta; 
}

// Clark变换
void ClarkTransform_I(PFC_State* PFC) 
{ 
        PFC->Ialpha = (2.0f/3.0f) * (PFC->Ia - 0.5f * PFC->Ib - 0.5f * PFC->Ic);
        PFC->Ibete = (2.0f/3.0f) * (SQRT3/2.0f * (PFC->Ib - PFC->Ic));   
}

// Park变换
void ParkTransform_I(PFC_State* PFC) 
{
    PFC->Ud =  PFC->Ialpha * PFC->cos_theta + PFC->Ubete * PFC->sin_theta;
    PFC->Uq = -PFC->Ialpha * PFC->sin_theta + PFC->Ubete * PFC->cos_theta; 
}

void Uabc_to_dq(PFC_State* PFC)  //dq变换
{
	PFC->Ud = 0.66666667f * (PFC->Ua * PFC->sin_theta + PFC->Ub * PFC->Sinwt_Lagging + PFC->Uc * PFC->Sinwt_Leading);
	PFC->Uq = 0.66666667f * (PFC->Ua * PFC->cos_theta + PFC->Ub * PFC->Coswt_Lagging + PFC->Uc * PFC->Coswt_Leading);

}

void dq_to_Uabc(PFC_State* PFC)  //dq反变换
{
	PFC->Ua = PFC->Uq * PFC->cos_theta + PFC->Ud * PFC->sin_theta;
	PFC->Ub = PFC->Uq * PFC->Coswt_Lagging + PFC->Ud * PFC->Sinwt_Lagging;
	PFC->Uc = PFC->Uq * PFC->Coswt_Leading + PFC->Ud * PFC->Sinwt_Leading;
}
// 逆Park变换（dq到αβ坐标系）
void InvParkTransform(PFC_State* PFC) 
{
    // Uα = Ud*cosθ - Uq*sinθ
    // Uβ = Ud*sinθ + Uq*cosθ
    PFC->Ualpha = PFC->Ud * PFC->cos_theta - PFC->Uq * PFC->sin_theta;
    PFC->Ubete  = PFC->Ud * PFC->sin_theta + PFC->Uq * PFC->cos_theta;
}
// PFC更新函数（整合PID计算）//锁住UA UB UC有幅值差异，误差比单相大
void PLL_Update(PFC_State* PFC, float Ua, float Ub, float Uc) 
{
    // 更新输入电压
    PFC->Ua = Ua;
    PFC->Ub = Ub;
    PFC->Uc = Uc;
    
    // 执行Clark变换
    ClarkTransform_U(PFC);
    
    // 执行Park变换
    ParkTransform_U(PFC);
    
    // 增量式PID计算
    float error = -PFC->Uq;  // 目标Uq=0
    float delta = PFC->Kp * (error - PFC->prev_error) + PFC->Ki * error ;
                      
    // 更新误差历史
    PFC->prev_prev_error = PFC->prev_error;
    PFC->prev_error = error;
    
    // 更新角度（限制在0~2π）
    PFC->theta += delta;
    if (PFC->theta > TWO_PI) PFC->theta -= TWO_PI;
    if (PFC->theta < 0) PFC->theta += TWO_PI;
    
    // 计算新角度的三角函数
    PFC->sin_theta = arm_sin_f32(PFC->theta);
    PFC->cos_theta = arm_cos_f32(PFC->theta);
		
		PFC->Sinwt_Leading = arm_sin_f32(PFC->theta+2.09439510239);
		PFC->Sinwt_Lagging = arm_sin_f32(PFC->theta-2.09439510239);
		PFC->Coswt_Leading = arm_cos_f32(PFC->theta+2.09439510239);
		PFC->Coswt_Lagging = arm_cos_f32(PFC->theta-2.09439510239);
}