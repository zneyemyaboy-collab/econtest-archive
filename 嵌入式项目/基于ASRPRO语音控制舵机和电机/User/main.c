#include "stm32f10x.h"
#include "Delay.h"
#include "OLED.h"
#include "Motor.h"
#include "Key.h"
#include "MyServo.h"
#include "pwm.h"

// 新增宏定义
#define RESET_ANGLE       90    // 复位角度
#define DUTY_TOLERANCE    1     // 占空比变化阈值（单位：%）
#define HOLD_TIME         400  // 新角度保持时间（ms）

// 全局变量
uint8_t Speed;

// 舵机1参数
static uint32_t prev_duty1 = 0;       // 前次占空比1
static uint32_t hold_timestamp1 = 0;  // 角度保持时间戳

// 舵机2参数
static uint32_t prev_duty2 = 0;       // 前次占空比2
static uint32_t hold_timestamp2 = 0;  // 角度保持时间戳

int main(void)
{
	Delay_ms(500);  // 等待舵机电源稳定
    Motor_Init();
    MyServo_Init();
    OLED_Init();
    PWM_Capture_ASRPRO_Init();
    		
    OLED_ShowString(1,1,"DutyC:");
    OLED_ShowString(2,1,"Angle:");
    OLED_ShowString(3,1,"Freq:");
    
    uint32_t sys_tick = 0;  // 系统时间基准

	MyServo_ChangeAngle_Pin7(90);  // PA7舵机
    MyServo_ChangeAngle_Pin6(90);  // PA6舵机
	
	OLED_ShowNum(2,7,90,4);    // 舵机1初始角度
    OLED_ShowNum(2,12,90,4);   // 舵机2初始角度
	
	PWR_WakeUpPinCmd(ENABLE);//唤醒引脚使能
	
    while(1)
    {
        sys_tick += 10;  // 每次循环+10ms
        
        /* 舵机1控制逻辑 */
        uint32_t current_duty1 = PWM_GetDuty();
        // 检测有效变化（超过阈值）
        if(abs(current_duty1 - prev_duty1) > DUTY_TOLERANCE) 
        {
            uint32_t angle = DutyCycle_To_Angle(current_duty1);
            uint32_t filtered_angle = TinyJudge(angle);
            
            MyServo_ChangeAngle_Pin7(filtered_angle-6);  // 立即响应新角度
			Delay_ms(500);
			MyServo_ChangeAngle_Pin7(180-filtered_angle);  // 立即响应新角度
            prev_duty1 = current_duty1;
            hold_timestamp1 = sys_tick;  // 记录生效时间
            
            OLED_ShowNum(2,7, filtered_angle,4);  // 显示实际角度
        }
        // 保持时间结束后复位
        else if((sys_tick - hold_timestamp1) > HOLD_TIME) 
        { 	
			
            MyServo_ChangeAngle_Pin7(RESET_ANGLE);
            OLED_ShowNum(2,7, RESET_ANGLE,4);  // 显示复位角度
        }
        /* 舵机2控制逻辑（相同结构） */
        uint32_t current_duty2 = PWM_GetDuty_2();
        if(abs(current_duty2 - prev_duty2) > DUTY_TOLERANCE)
        {
            uint32_t angle2 = DutyCycle_To_Angle(current_duty2);
            uint32_t filtered_angle2 = TinyJudge(angle2);
            
            MyServo_ChangeAngle_Pin6(180-filtered_angle2);
			Delay_ms(500);
			MyServo_ChangeAngle_Pin6(filtered_angle2);
            prev_duty2 = current_duty2;
            hold_timestamp2 = sys_tick;
            
            OLED_ShowNum(2,12, filtered_angle2,4);
        }
        else if((sys_tick - hold_timestamp2) > HOLD_TIME)
        {
            MyServo_ChangeAngle_Pin6(RESET_ANGLE);
            OLED_ShowNum(2,12, RESET_ANGLE,4);
        }

        /* 实时显示数据 */
        // 舵机1
        OLED_ShowNum(1,7, current_duty1,4);
        OLED_ShowNum(3,6, PWM_GetFreq(),4);
        // 舵机2
        OLED_ShowNum(1,12, current_duty2,4);
        OLED_ShowNum(3,12, PWM_GetFreq_2(),4);

        Delay_ms(10);  // 控制采样率
		
    }
}