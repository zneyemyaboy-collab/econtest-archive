#include "MyIIC_Motor.h"
#include "stdio.h"
#include "tim.h"

extern I2C_HandleTypeDef hi2c1;  // 根据实际使用的I2C修改
extern I2C_HandleTypeDef hi2c2;  // 根据实际使用的I2C修改
	
// 速度计算变量
static volatile float _instantSpeedRPM = 0.0f;
static volatile int32_t _pulseDifference = 0;
static volatile uint32_t _lastSpeedTime = 0;

// I2C速度计算相关变量
static float _lastAngle = 0;
static uint32_t _lastSpeedTime_I2C = 0;
static float _currentSpeedRPM = 0.0f;
static float _filteredSpeedRPM_I2C = 0.0f;
static uint32_t _minSamplePeriod_I2C = 5; // 最小采样周期5ms

static float _lastAngle2 = 0;
static uint32_t _lastSpeedTime_I2C2 = 0;
static float _currentSpeedRPM2 = 0.0f;
static float _filteredSpeedRPM_I2C2 = 0.0f;
static uint32_t _minSamplePeriod_I2C2 = 5; // 最小采样周期5ms

#define AS5600_I2C_ADDR      (_ams5600_Address << 1)          // I2C设备地址

/*******************************************************************************
* I2C读写函数 - 使用HAL库硬件I2C
*******************************************************************************/
/**
  * @brief  读取AS5600一个字节
  * @param  reg_addr: 寄存器地址
  * @retval 读取的数据
  */
uint8_t AS5600_ReadOneByte(uint8_t reg_addr)
{
    uint8_t data = 0;
    HAL_I2C_Mem_Read(&hi2c1, _ams5600_Address << 1, reg_addr, 
                     I2C_MEMADD_SIZE_8BIT, &data, 1, 100);
    return data;
}

uint8_t AS5600_ReadOneByte2(uint8_t reg_addr)
{
    uint8_t data = 0;
    HAL_I2C_Mem_Read(&hi2c2, _ams5600_Address << 1, reg_addr, 
                     I2C_MEMADD_SIZE_8BIT, &data, 1, 100);
    return data;
}

/**
  * @brief  读取AS5600两个字节
  * @param  reg_addr_hi: 高字节寄存器地址
  * @param  reg_addr_lo: 低字节寄存器地址  
  * @retval 组合后的16位数据
  */
uint16_t AS5600_ReadTwoBytes(uint8_t reg_addr_hi, uint8_t reg_addr_lo)
{
    uint16_t retVal = 0;
    uint8_t low = 0, high = 0;
    
    /* 读取低字节 */
    low = AS5600_ReadOneByte(reg_addr_lo);
    
    /* 读取高字节 */  
    high = AS5600_ReadOneByte(reg_addr_hi);
    
    retVal = (high << 8) | low;
    return retVal;
}

uint16_t AS5600_ReadTwoBytes2(uint8_t reg_addr_hi, uint8_t reg_addr_lo)
{
    uint16_t retVal = 0;
    uint8_t low = 0, high = 0;
    
    /* 读取低字节 */
    low = AS5600_ReadOneByte2(reg_addr_lo);
    
    /* 读取高字节 */  
    high = AS5600_ReadOneByte2(reg_addr_hi);
    
    retVal = (high << 8) | low;
    return retVal;
}


/**
  * @brief  向AS5600写入一个字节
  * @param  reg_addr: 寄存器地址
  * @param  data: 要写入的数据
  */
void AS5600_WriteOneByte(uint8_t reg_addr, uint8_t data)
{
    HAL_I2C_Mem_Write(&hi2c1, _ams5600_Address << 1, reg_addr,
                      I2C_MEMADD_SIZE_8BIT, &data, 1, 100);
    HAL_Delay(2);
}

void AS5600_WriteOneByte2(uint8_t reg_addr, uint8_t data)
{
    HAL_I2C_Mem_Write(&hi2c2, _ams5600_Address << 1, reg_addr,
                      I2C_MEMADD_SIZE_8BIT, &data, 1, 100);
    HAL_Delay(2);
}

/**
  * @brief  向AS5600写入两个字节
  * @param  reg_addr_hi: 高字节寄存器地址
  * @param  reg_addr_lo: 低字节寄存器地址
  * @param  data: 要写入的16位数据
  */
void AS5600_WriteTwoBytes(uint8_t reg_addr_hi, uint8_t reg_addr_lo, uint16_t data)
{
    uint8_t high_byte = (data >> 8) & 0xFF;
    uint8_t low_byte = data & 0xFF;
    
    AS5600_WriteOneByte(reg_addr_hi, high_byte);
    AS5600_WriteOneByte(reg_addr_lo, low_byte);
}

void AS5600_WriteTwoBytes2(uint8_t reg_addr_hi, uint8_t reg_addr_lo, uint16_t data)
{
    uint8_t high_byte = (data >> 8) & 0xFF;
    uint8_t low_byte = data & 0xFF;
    
    AS5600_WriteOneByte2(reg_addr_hi, high_byte);
    AS5600_WriteOneByte2(reg_addr_lo, low_byte);
}


/*******************************************************************************
* AS5600功能函数
*******************************************************************************/
/** 
 * @brief  直接读取AS5600原始角度值（0-4095）
 * @retval 原始角度值
 */ 
int16_t AS5600_getRawAngle(void)
{
    return AS5600_ReadTwoBytes(_raw_ang_hi, _raw_ang_lo);
}

int16_t AS5600_getRawAngle2(void)
{
    return AS5600_ReadTwoBytes2(_raw_ang_hi, _raw_ang_lo);
}

/***************************Angle & Speed**********************/
/**
  * @brief  将原始角度转换为度
  * @param  newAngle: 原始角度值(0,4095)
  * @retval 角度值(度)
  */
float AS5600_GetAngle(void)
{
	uint32_t AngleData = AS5600_getRawAngle();
//    return AngleData * 0.0879120879f;
	    return AngleData * 0.001534355360195f;
}

float AS5600_GetAngle2(void)
{
	uint32_t AngleData = AS5600_getRawAngle2();
//    return AngleData * 0.0879120879f;
	    return AngleData * 0.001534355360195f;
}

/**
  * @brief  基于I2C角度读取的速度计算
  */
void AS5600_Speed_Init_I2C(void)
{
    _lastAngle = AS5600_GetAngle();
    _lastSpeedTime = HAL_GetTick();
    _currentSpeedRPM = 0.0f;
}

void AS5600_Speed_Init_I2C2(void)
{
    _lastAngle2 = AS5600_GetAngle2();
    _lastSpeedTime = HAL_GetTick();
    _currentSpeedRPM2 = 0.0f;
}

/** 
 * @brief  基于I2C的高精度角速度计算（使用定时器）
 * @retval 角速度值(弧度/秒)
 */ 
float AS5600_GetSpeed(void) 
{ 
    static float last_angle = 0.0f; 
    static uint32_t last_time = 0; 
    static float filtered_velocity = 0.0f; 
    
    // 预计算常量 
    const float TWO_PI = 6.283185307179586f; 
    const uint32_t MIN_DT_MS = 5;                // 最小时间间隔 
    const uint32_t MAX_DT_MS = 500;              // 最大时间间隔 
    
    // 角速度限制参数（弧度/秒）
    const float MAX_ANG_VEL = 523.5988f;         // ≈5000 RPM 对应的角速度
    const float MIN_ANG_VEL_DEADZONE = 0.2094f;  // ≈2 RPM 对应的角速度死区
    const float MAX_ACCEL = 104.7198f;           // ≈1000 RPM/s 对应的角加速度
    
    // 第一次调用初始化 
    if (last_time == 0) 
    { 
        last_angle = AS5600_GetAngle(); 
        last_time = HAL_GetTick(); 
        return 0.0f; 
    } 
    
    // 获取当前值 
    float current_angle = AS5600_GetAngle(); 
    uint32_t current_time = HAL_GetTick(); 
    uint32_t dt_ms = current_time - last_time; 
    
    // 时间间隔太短，返回滤波值 
    if (dt_ms < MIN_DT_MS) 
    { 
        return filtered_velocity; 
    } 
    
    // 处理超时 
    if (dt_ms > MAX_DT_MS) 
    { 
        last_angle = current_angle; 
        last_time = current_time; 
        return filtered_velocity; 
    } 
    
    // 计算时间间隔（秒） 
    float dt_sec = (float)dt_ms * 0.001f; 
    
    // 计算角度差并处理溢出 
    float angle_diff = current_angle - last_angle; 
    
    // 角度溢出处理 
    if (angle_diff > PI) 
    { 
        angle_diff -= TWO_PI; 
    } 
    else if (angle_diff < -PI) 
    { 
        angle_diff += TWO_PI; 
    } 
    
    // 计算角速度（弧度/秒）
    float angular_velocity = angle_diff / dt_sec; 
    
    // 范围限制（±最大角速度） 
    if (angular_velocity > MAX_ANG_VEL) 
    { 
        angular_velocity = MAX_ANG_VEL; 
    } 
    else if (angular_velocity < -MAX_ANG_VEL) 
    { 
        angular_velocity = -MAX_ANG_VEL; 
    } 
    
    // 死区处理（±最小角速度） 
    if (fabsf(angular_velocity) < MIN_ANG_VEL_DEADZONE) 
    { 
        angular_velocity = 0.0f; 
    } 
    
    // 变化率限制（最大角加速度） 
    static float last_raw_velocity = 0.0f; 
    float max_change = MAX_ACCEL * dt_sec; 
    float velocity_change = angular_velocity - last_raw_velocity; 
    
    if (fabsf(velocity_change) > max_change) 
    { 
        if (velocity_change > 0) 
        { 
            angular_velocity = last_raw_velocity + max_change; 
        } 
        else 
        { 
            angular_velocity = last_raw_velocity - max_change; 
        } 
    } 
    
    last_raw_velocity = angular_velocity; 
    
    // 自适应滤波 
    // 计算当前速度变化率 
    static float last_filtered_velocity = 0.0f; 
    float velocity_change_mag = fabsf(angular_velocity - last_filtered_velocity); 
    
    // 根据速度变化率动态调整滤波系数 
    float alpha; 
    if (velocity_change_mag > 20.0f) {          // 快速变化 
        alpha = 0.3f; 
    } 
    else if (velocity_change_mag > 5.0f) {      // 中等变化 
        alpha = 0.15f; 
    } 
    else if (velocity_change_mag > 1.0f) {      // 慢速变化 
        alpha = 0.08f; 
    } 
    else {                                      // 几乎静止 
        alpha = 0.05f; 
    } 
    
    // 应用滤波 
    filtered_velocity = alpha * angular_velocity + (1.0f - alpha) * filtered_velocity; 
    last_filtered_velocity = filtered_velocity; 
    
    // 更新状态 
    last_angle = current_angle; 
    last_time = current_time; 
    
    return filtered_velocity; 
}

float AS5600_GetSpeed2(void) 
{ 
    static float last_angle = 0.0f; 
    static uint32_t last_time = 0; 
    static float filtered_velocity = 0.0f; 
    
    // 预计算常量 
    const float TWO_PI = 6.283185307179586f; 
    const uint32_t MIN_DT_MS = 5;                // 最小时间间隔 
    const uint32_t MAX_DT_MS = 500;              // 最大时间间隔 
    
    // 角速度限制参数（弧度/秒）
    const float MAX_ANG_VEL = 523.5988f;         // ≈5000 RPM 对应的角速度
    const float MIN_ANG_VEL_DEADZONE = 0.2094f;  // ≈2 RPM 对应的角速度死区
    const float MAX_ACCEL = 104.7198f;           // ≈1000 RPM/s 对应的角加速度
    
    // 第一次调用初始化 
    if (last_time == 0) 
    { 
        last_angle = AS5600_GetAngle2(); 
        last_time = HAL_GetTick(); 
        return 0.0f; 
    } 
    
    // 获取当前值 
    float current_angle = AS5600_GetAngle2(); 
    uint32_t current_time = HAL_GetTick(); 
    uint32_t dt_ms = current_time - last_time; 
    
    // 时间间隔太短，返回滤波值 
    if (dt_ms < MIN_DT_MS) 
    { 
        return filtered_velocity; 
    } 
    
    // 处理超时 
    if (dt_ms > MAX_DT_MS) 
    { 
        last_angle = current_angle; 
        last_time = current_time; 
        return filtered_velocity; 
    } 
    
    // 计算时间间隔（秒） 
    float dt_sec = (float)dt_ms * 0.001f; 
    
    // 计算角度差并处理溢出 
    float angle_diff = current_angle - last_angle; 
    
    // 角度溢出处理 
    if (angle_diff > PI) 
    { 
        angle_diff -= TWO_PI; 
    } 
    else if (angle_diff < -PI) 
    { 
        angle_diff += TWO_PI; 
    } 
    
    // 计算角速度（弧度/秒）
    float angular_velocity = angle_diff / dt_sec; 
    
    // 范围限制（±最大角速度） 
    if (angular_velocity > MAX_ANG_VEL) 
    { 
        angular_velocity = MAX_ANG_VEL; 
    } 
    else if (angular_velocity < -MAX_ANG_VEL) 
    { 
        angular_velocity = -MAX_ANG_VEL; 
    } 
    
    // 死区处理（±最小角速度） 
    if (fabsf(angular_velocity) < MIN_ANG_VEL_DEADZONE) 
    { 
        angular_velocity = 0.0f; 
    } 
    
    // 变化率限制（最大角加速度） 
    static float last_raw_velocity = 0.0f; 
    float max_change = MAX_ACCEL * dt_sec; 
    float velocity_change = angular_velocity - last_raw_velocity; 
    
    if (fabsf(velocity_change) > max_change) 
    { 
        if (velocity_change > 0) 
        { 
            angular_velocity = last_raw_velocity + max_change; 
        } 
        else 
        { 
            angular_velocity = last_raw_velocity - max_change; 
        } 
    } 
    
    last_raw_velocity = angular_velocity; 
    
    // 自适应滤波 
    // 计算当前速度变化率 
    static float last_filtered_velocity = 0.0f; 
    float velocity_change_mag = fabsf(angular_velocity - last_filtered_velocity); 
    
    // 根据速度变化率动态调整滤波系数 
    float alpha; 
    if (velocity_change_mag > 20.0f) {          // 快速变化 
        alpha = 0.3f; 
    } 
    else if (velocity_change_mag > 5.0f) {      // 中等变化 
        alpha = 0.15f; 
    } 
    else if (velocity_change_mag > 1.0f) {      // 慢速变化 
        alpha = 0.08f; 
    } 
    else {                                      // 几乎静止 
        alpha = 0.05f; 
    } 
    
    // 应用滤波 
    filtered_velocity = alpha * angular_velocity + (1.0f - alpha) * filtered_velocity; 
    last_filtered_velocity = filtered_velocity; 
    
    // 更新状态 
    last_angle = current_angle; 
    last_time = current_time; 
    
    return filtered_velocity; 
}

//从电机
float AS5600_GetSpeed_RPM_I2C_Precise2(void) 
{
    static float last_angle = 0.0f;
    static uint32_t last_time = 0.0f;
    static float filtered_speed = 0.0f;
    
    // 预计算常量
    const float RAD_S_TO_RPM = 9.549296585513721f;   // 60/(2π)
    const float TWO_PI = 6.283185307179586f;
    const float MIN_DT_MS = 5;                // 最小时间间隔
    const float MAX_DT_MS = 500;              // 最大时间间隔
    
    // 第一次调用初始化
    if (last_time == 0) 
    {
        last_angle = AS5600_GetAngle2();
        last_time = HAL_GetTick();
        return 0.0f;
    }
    
    // 获取当前值
    float current_angle = AS5600_GetAngle2();
    uint32_t current_time = HAL_GetTick();
    uint32_t dt_ms = current_time - last_time;
    
    // 时间间隔太短，返回滤波值
    if (dt_ms < MIN_DT_MS) 
    {
        return filtered_speed;
    }
    
    // 处理超时
    if (dt_ms > MAX_DT_MS) 
    {
        last_angle = current_angle;
        last_time = current_time;
        return filtered_speed;
    }
    
    // 计算时间间隔（秒）
    float dt_sec = (float)dt_ms * 0.001f;
    
    // 计算角度差并处理溢出
    float angle_diff = current_angle - last_angle;
    
    // 角度溢出处理
    if (angle_diff > PI) 
    {
        angle_diff -= TWO_PI;
    }
    else if (angle_diff < -PI) 
    {
        angle_diff += TWO_PI;
    }
    
    // 计算角速度并转换为RPM
    float angular_velocity = angle_diff / dt_sec;
    float raw_rpm = angular_velocity * RAD_S_TO_RPM;
    
    // 范围限制（±5000 RPM）
    if (raw_rpm > 5000.0f) raw_rpm = 5000.0f;
    if (raw_rpm < -5000.0f) raw_rpm = -5000.0f;
    
    // 死区处理（±2 RPM）
    if (fabsf(raw_rpm) < 2.0f) 
    {
        raw_rpm = 0.0f;
    }
    
    // 变化率限制（1000 RPM/s 加速度限制）
    static float last_raw_rpm = 0.0f;
    float max_change = 1000.0f * dt_sec;
    float rpm_change = raw_rpm - last_raw_rpm;
    
    if (fabsf(rpm_change) > max_change) 
    {
        if (rpm_change > 0) 
            raw_rpm = last_raw_rpm + max_change;
        else 
            raw_rpm = last_raw_rpm - max_change;
    }
    
    last_raw_rpm = raw_rpm;
    
    // 自适应滤波
    // 计算当前速度变化率
    static float last_filtered_speed = 0.0f;
    float speed_change = fabsf(raw_rpm - last_filtered_speed);
    
    // 根据速度变化率动态调整滤波系数
    // 变化率大时用较小的alpha（快速响应），变化率小时用较大的alpha（平滑）
    float alpha;
    if (speed_change > 200.0f) {          // 快速变化
        alpha = 0.3f;
    } else if (speed_change > 50.0f) {    // 中等变化
        alpha = 0.15f;
    } else if (speed_change > 10.0f) {    // 慢速变化
        alpha = 0.08f;
    } else {                              // 几乎静止
        alpha = 0.05f;
    }
    
    // 应用滤波
    filtered_speed = alpha * raw_rpm + (1.0f - alpha) * filtered_speed;
    last_filtered_speed = filtered_speed;
    
    // 更新状态
    last_angle = current_angle;
    last_time = current_time;
    
    return filtered_speed;
}


float AS5600_GetSpeed_RadPerSec(void) 
{
    static struct {
        float last_angle_deg;
        uint32_t last_time;
        float filtered_speed;
        float last_raw_speed;
        float last_delta_deg;
    } s = {0};
    
    // 初始化
    if (s.last_time == 0) 
    {
        s.last_angle_deg = AS5600_GetAngle();
        s.last_time = HAL_GetTick();
        return 0.0f;
    }
    
    // 读取当前数据
    float current_angle_deg = AS5600_GetAngle();
    uint32_t current_time = HAL_GetTick();
    uint32_t dt_ms = current_time - s.last_time;
    
    // 时间检查
    if (dt_ms < 15 || dt_ms > 200) 
    {
        if (dt_ms > 200) 
        {
            // 超时重置
            s.last_angle_deg = current_angle_deg;
            s.last_time = current_time;
        }
        return s.filtered_speed;
    }
    
    // 计算角度差
    float delta_deg = current_angle_deg - s.last_angle_deg;
    
    // 智能溢出检测（基于历史趋势）
    float expected_max_delta = 300.0f;  // 根据你的电机调整
    
    // 如果变化异常大，且与上次变化方向相反，可能是溢出
    if (fabsf(delta_deg) > expected_max_delta) 
    {
        if (s.last_delta_deg * delta_deg < 0) 
        {
            // 方向突变且幅度大，很可能是溢出
            if (delta_deg > 0) 
            {
                delta_deg -= 360.0f;
            }
            else 
            {
                delta_deg += 360.0f;
            }
        }
        else 
        {
            // 保持同方向但幅度大，可能是异常值
            // 使用历史趋势平滑
            delta_deg = s.last_delta_deg * 0.5f;
        }
    }
    
    // 保存本次变化用于下次判断
    s.last_delta_deg = delta_deg;
    
    // 转换为弧度并计算速度
    float delta_rad = delta_deg * M_PI / 180.0f;
    float dt_sec = dt_ms * 0.001f;
    float raw_speed = delta_rad / dt_sec;
    
    // 简单但有效的异常值剔除
    float max_speed = 300.0f;  // 保守的最大速度
    if (fabsf(raw_speed) > max_speed) 
    {
        // 异常值，使用滤波值
        raw_speed = s.filtered_speed;
    }
    
    // 保存原始速度
    s.last_raw_speed = raw_speed;
    
    // 自适应滤波
    float alpha;
    
    // 基于速度差的自适应
    float speed_diff = fabsf(raw_speed - s.filtered_speed);
    
    if (speed_diff > 100.0f) 
    {
        alpha = 0.7f;  // 差异大，快速跟踪
    }
    else if (speed_diff > 10.0f) 
    {
        alpha = 0.3f;  // 差异中等
    }
    else 
    {
        alpha = 0.1f;  // 差异小，强滤波
    }
    
    // 低速增强滤波
    if (fabsf(s.filtered_speed) < 5.0f) 
    {
        alpha *= 0.5f;
    }
    
    // 滤波
    s.filtered_speed = alpha * raw_speed + (1.0f - alpha) * s.filtered_speed;
    
    // 零速死区
    if (fabsf(s.filtered_speed) < 0.1f) 
    {
        s.filtered_speed = 0.0f;
    }
    
    // 更新状态
    s.last_angle_deg = current_angle_deg;
    s.last_time = current_time;
    
    return s.filtered_speed;
}

/**
  * @brief  获取角速度（度/秒）
  * @retval 滤波后的角速度（度/秒）
  */
float AS5600_GetSpeed_DPS(void)
{
    static uint32_t last_angle_time = 0;
    static float last_angle = 0.0f;      // 改为float，存储角度值（度）
    static float filtered_speed_dps = 0.0f;
    
    // 获取当前角度（度）和时间
    float current_angle = AS5600_GetAngle();  // 假设返回的是0-360度
    uint32_t current_time = HAL_GetTick();
    
    // 首次调用初始化
    if (last_angle_time == 0)
    {
        last_angle = current_angle;
        last_angle_time = current_time;
        return 0.0f;
    }
    
    // 计算时间差（处理32位溢出）
    uint32_t time_diff;
    if (current_time >= last_angle_time)
    {
        time_diff = current_time - last_angle_time;
    }
    else
    {
        // 处理HAL_GetTick()溢出
        time_diff = (0xFFFFFFFF - last_angle_time) + current_time + 1;
    }
    
    // 增加最小时间间隔
    if (time_diff >= 10)  // 10ms最小间隔
    {
        // 计算角度差（度）
        float angle_diff = current_angle - last_angle;
        
        // 正确处理360°边界溢出
        // 当角度从359°跳到1°，实际变化只有2°，不是-358°
        if (angle_diff > 180.0f)
        {
            angle_diff -= 360.0f;  // 比如：1° - 359° = -358° → -358-360 = 2°
        }
        else if (angle_diff < -180.0f)
        {
            angle_diff += 360.0f;  // 比如：359° - 1° = 358° → 358+360 = -2°
        }
        
        // 计算角速度（度/秒）
        // 公式：角速度 = 角度差(度) × 1000 / 时间差(ms)
        float speed_dps = (angle_diff * 1000.0f) / (float)time_diff;
        
        // 防止异常值
        const float MAX_SPEED_DPS = 6000.0f;  // 最大角速度 6000°/s = 100RPM
        if (speed_dps > MAX_SPEED_DPS || speed_dps < -MAX_SPEED_DPS)
        {
            // 如果异常，使用上次的滤波值
            speed_dps = filtered_speed_dps;
        }
        
        // 更新静态变量
        last_angle = current_angle;
        last_angle_time = current_time;
        
        // 滤波（α=0.1表示时间常数约10个采样）
        float alpha = 0.1f;
        filtered_speed_dps = alpha * speed_dps + (1.0f - alpha) * filtered_speed_dps;
        
        // 低速死区（可选）
        if (fabs(filtered_speed_dps) < 1.0f)
        {
            filtered_speed_dps = 0.0f;
        }
    }
    
    return filtered_speed_dps;
}

float AS5600_angle_difference(float a, float b)
{
    float diff = a - b;
    
    // 使用除法取整，避免循环
    diff = diff - value_2pi * floorf((diff + M_PI) / value_2pi);
    
    return diff;
}

