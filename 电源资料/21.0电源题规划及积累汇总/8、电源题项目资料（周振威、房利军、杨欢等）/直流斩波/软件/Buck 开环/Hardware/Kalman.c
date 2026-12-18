#include "Kalman.h"

Kalman kfp;

void Kalman_Init()
{
	kfp.Last_P = 1;			
	kfp.Now_P = 0;		
	kfp.out = 0;			
	kfp.Kg = 0;		
	kfp.Q = 0.01;
	kfp.R = 0.01;
}

/**
 *卡尔曼滤波器
 *@param 	Kalman *kfp 卡尔曼结构体参数
 *   			float input 需要滤波的参数的测量值（即传感器的采集值）
 *@return 滤波后的参数（最优值）
 */
float KalmanFilter(Kalman *kfp,float input)
{
   //预测协方差方程：k时刻系统估算协方差 = k-1时刻的系统协方差 + 过程噪声协方差
   kfp->Now_P = kfp->Last_P + kfp->Q;
   //卡尔曼增益方程：卡尔曼增益 = k时刻系统估算协方差 / （k时刻系统估算协方差 + 观测噪声协方差）
   kfp->Kg = kfp->Now_P / (kfp->Now_P + kfp->R);
   //更新最优值方程：k时刻状态变量的最优值 = 状态变量的预测值 + 卡尔曼增益 * （测量值 - 状态变量的预测值）
   kfp->out = kfp->out + kfp->Kg * (input -kfp->out);//因为这一次的预测值就是上一次的输出值
   //更新协方差方程: 本次的系统协方差付给 kfp->LastP 威下一次运算准备。
   kfp->Last_P = (1-kfp->Kg) * kfp->Now_P;
   return kfp->out;
}

// 快速排序函数
void quick_sort(float num[], int l, int r) 
{
    if (l < r) 
		{
        int i = l, j = r;
        float x = num[i];
        
        while (i < j) 
				{
            while (i < j && num[j] > x)
                j--; 
            if (i < j)
                num[i++] = num[j];
            
            while (i < j && num[i] < x)
                i++; 
            if (i < j)
                num[j--] = num[i];
        }
        
        num[i] = x;
        quick_sort(num, l, i - 1);
        quick_sort(num, i + 1, r);
    }
}


/*//////////////////////////////////////////////////////////////////////////
方法一：限幅滤波法
方法：根据经验判断，确定两次采样允许的最大偏差值（设为A），每次检测到新值时判断：
      如果本次值与上次值之差<=A，则本次值有效，
      如果本次值与上次值之差>A，则本次值无效，放弃本次值，用上次值代替本次值。
优点：能克服偶然因素引起的脉冲干扰
缺点：无法抑制周期性的干扰，平滑度差
//////////////////////////////////////////////////////////////////////////*/
float limit_filter(float current_value, float previous_value, float max_change) 
{
    float filtered_value;

    // 计算当前值与前一个值的变化量
    float change = current_value - previous_value;

    // 如果变化量超过最大允许的变化量，则使用前一个值加上最大变化量或减去最大变化量
    if (change > max_change)
        return -1;
    else if (change < -max_change)
        return -1;

    return filtered_value;
}

/*//////////////////////////////////////////////////////////////////////////
方法二：中位值滤波法
方法： 连续采样N次（N取奇数），把N次采样值按大小排列，取中间值为本次有效值。
优点：克服偶然因素（对温度、液位的变化缓慢的被测参数有良好的滤波效果）
缺点：对流量、速度等快速变化的参数不宜
//////////////////////////////////////////////////////////////////////////*/
float median_filter(float *values, int size) 
{
    // 对输入数组进行排序（快速排序）
    quick_sort(values,0,size-1);

    // 返回中间值
    return size % 2 ? values[size / 2] : (values[size / 2 - 1] + values[size / 2]) / 2.0;
}

/*//////////////////////////////////////////////////////////////////////////
方法三：算术平均滤波法
方法：连续取N个采样值进行算术平均运算：（ N值的选取：一般流量，N=12；压力：N=4。）
      N值较大时：信号平滑度较高，但灵敏度较低；
      N值较小时：信号平滑度较低，但灵敏度较高；     
优点：适用于对一般具有随机干扰的信号进行滤波；这种信号的特点是有一个平均值，信号在某一数值范围附近上下波动
缺点：对于测量速度较慢或要求数据计算速度较快的实时控制不适用，比较浪费RAM。
//////////////////////////////////////////////////////////////////////////*/
float arithmetic_mean_filter(float *values, int size) 
{
    float sum = 0.0;
    // 对输入数组进行排序（快速排序）
    quick_sort(values,0,size-1);
    // 计算输入数组的总和
    for (int i = 0; i < size; i++) 
	  {
        sum += values[i];
    }

    // 计算平均值并返回
    return sum / size;
}

/*//////////////////////////////////////////////////////////////////////////
方法四：中位值平均滤波法（又称防脉冲干扰平均滤波法）
方法： 采一组队列去掉最大值和最小值后取平均值，     （N值的选取：3-14）。 
      相当于“中位值滤波法”+“算术平均滤波法”。
      连续采样N个数据，去掉一个最大值和一个最小值，
      然后计算N-2个数据的算术平均值。    
优点： 融合了“中位值滤波法”+“算术平均滤波法”两种滤波法的优点。
       对于偶然出现的脉冲性干扰，可消除由其所引起的采样值偏差。
       对周期干扰有良好的抑制作用。
       平滑度高，适于高频振荡的系统。
缺点：对于测量速度较慢或要求数据计算速度较快的实时控制不适用，比较浪费RAM。
//////////////////////////////////////////////////////////////////////////*/
float median_mean_filter(float values[], int sumsize) 
{
    if (sumsize < 3) 
		{
        // 处理异常情况：sumsize不够大，无法取三个值
        return 0;
    }

    // 对输入数组进行排序（快速排序）
    quick_sort(values, 0, sumsize - 1);

    // 计算中间位置的索引
    int mid = sumsize / 2;

    // 求和中间值和其相邻值
    float filtered_value = (values[mid] + values[mid - 1] + values[mid + 1])/3;

    // 返回中间值的平均值
    return filtered_value;
}

/*//////////////////////////////////////////////////////////////////////////
方法五： 消抖滤波法
方法：  设置一个滤波计数器，将每次采样值与当前有效值比较：
       如果采样值=当前有效值，则计数器清零；
       如果采样值<>当前有效值，则计数器+1，并判断计数器是否>=上限N（溢出）；
       如果计数器溢出，则将本次值替换当前有效值，并清计数器。
优点：  对于变化缓慢的被测参数有较好的滤波效果；
        可避免在临界值附近控制器的反复开/关跳动或显示器上数值抖动。
缺点：  对于快速变化的参数不宜；
       如果在计数器溢出的那一次采样到的值恰好是干扰值,则会将干扰值当作有效值导入系统。
//////////////////////////////////////////////////////////////////////////*/

#define MAX_COUNTER 5 // 滤波计数器的上限值
// 消抖滤波函数
/*
input：当前采样到的输入值，表示当前的测量值或输入值。
last_valid_value：指向上一个有效值的指针，在函数内部用于保存和更新当前有效的值。
counter：指向滤波计数器的指针，用于记录连续不同采样值与当前有效值的次数，超过预设上限时更新为新的有效值。
*/
float debouncing_filter(float input, float *last_valid_value, int *counter) 
{
    if (input == *last_valid_value) 
		{
        *counter = 0; // 采样值等于当前有效值，计数器清零
    } 
		else 
		{
        (*counter)++; // 采样值不等于当前有效值，计数器加1
        if (*counter >= MAX_COUNTER) 
				{
            // 计数器溢出，将本次值替换当前有效值，并清计数器
            *last_valid_value = input;
            *counter = 0;
        }
    }
    return *last_valid_value;
}