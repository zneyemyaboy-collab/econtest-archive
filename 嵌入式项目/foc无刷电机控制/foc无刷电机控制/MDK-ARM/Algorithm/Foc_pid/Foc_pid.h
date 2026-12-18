/*
 * pid.h
 *
 *  Created on: Jun 18, 2023
 *      Author: hht
 */

#ifndef _FOC_PID_H_
#define _FOC_PID_H_

struct PIDController{
	float P; 
	float I; 
	float D; 
	float output_ramp;
	float limit;
    float error_prev; 
    float output_prev;
    float integral_prev; 
};
float PID_operator(float error, struct PIDController* pid);
#endif
