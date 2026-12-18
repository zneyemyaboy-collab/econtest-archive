#include "pid.h"

void pi_init(PI_CONTROLLER *pi, float kp, float ki, float dt, float out_min, float out_max, float int_min, float int_max) 
{
    pi->kp = kp;
    pi->ki = ki;
    pi->dt = dt;
    pi->integral = 0.0f;
    pi->prev_error = 0.0f;
    pi->out_min = out_min;
    pi->out_max = out_max;
    pi->int_min = int_min;
    pi->int_max = int_max;
}


float pi_controller(PI_CONTROLLER *pi, float setpoint, float measurement) 
{
    float error = setpoint - measurement;
    pi->integral += error * pi->dt;

    // 限制积分器输出
    if (pi->integral > pi->int_max) {
        pi->integral = pi->int_max;
    } else if (pi->integral < pi->int_min) {
        pi->integral = pi->int_min;
    }

    float output = pi->kp * error + pi->ki * pi->integral;

    // 限制控制器输出
    if (output > pi->out_max) {
        output = pi->out_max;
    } else if (output < pi->out_min) {
        output = pi->out_min;
    }

    return output;
}

