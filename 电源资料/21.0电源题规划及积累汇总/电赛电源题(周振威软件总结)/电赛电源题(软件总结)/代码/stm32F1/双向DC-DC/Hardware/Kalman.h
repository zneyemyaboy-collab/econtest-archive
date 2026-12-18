#ifndef Kalman_H
#define Kalman_H

#include "sys.h"

typedef struct 
{
    float Last_P;//上次估算协方差 不可以为0 ! ! ! ! ! 
    float Now_P;//当前估算协方差
    float out;//卡尔曼滤波器输出
    float Kg;//卡尔曼增益
    float Q;//过程噪声协方差
    float R;//观测噪声协方差
}Kalman;

void Kalman_Init(void);
float KalmanFilter(Kalman *kfp,float input);
float limit_filter(float current_value, float previous_value, float max_change);
float median_filter(float *values, int size);
float arithmetic_mean_filter(float *values, int size);
float median_mean_filter(float values[], int sumsize);
float debouncing_filter(float input, float *last_valid_value, int *counter);
void quick_sort(float num[], int l, int r);

extern Kalman kfp;

#endif
