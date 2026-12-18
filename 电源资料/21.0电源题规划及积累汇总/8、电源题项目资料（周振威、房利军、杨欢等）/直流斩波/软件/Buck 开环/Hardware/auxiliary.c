#include "auxiliary.h"

/**************************************************************************
功能: 在字符串中查找子字符串
输入: str: 主字符串的起始地址
      str2: 子字符串的起始地址
输出: 主字符串中子字符串的起始位置（索引），若未找到则返回0
用途: 此函数用于在一个字符串中查找另一个字符串的位置。
参数: str: 主字符串的起始地址
      str2: 子字符串的起始地址
返回值: 主字符串中子字符串的起始位置（索引），若未找到则返回0
**************************************************************************/
uint16_t str_contain_str(unsigned char *str, unsigned char *str2)
{
    unsigned char *str_temp, *str_temp2;
    str_temp = str;
    str_temp2 = str2;
    while (*str_temp)
    {
        if (*str_temp == *str_temp2)
        {
            while (*str_temp2)
            {
                if (*str_temp++ != *str_temp2++)
                {
                    str_temp = str_temp - (str_temp2 - str2) + 1;
                    str_temp2 = str2;
                    break;
                }
            }
            if (!*str_temp2)
            {
                return (str_temp - str);
            }
        }
        else
        {
            str_temp++;
        }
    }
    return 0;
}

/**************************************************************************
功能: 选择排序
输入: a: 待排序数组的指针
      len: 数组的长度
输出: 对数组进行选择排序，无返回值
用途: 此函数用于对一个整数数组进行选择排序。
参数: a: 待排序数组的指针
      len: 数组的长度
返回值: 无
**************************************************************************/
void selection_sort(int *a, int len)
{
    int i, j, mi, t;
    for (i = 0; i < len - 1; i++)
    {
        mi = i;
        for (j = i + 1; j < len; j++)
        {
            if (a[mi] > a[j])
            {
                mi = j;
            }
        }

        if (mi != i)
        {
            t = a[mi];
            a[mi] = a[i];
            a[i] = t;
        }
    }
}

// int型 取绝对值函数
int abs_int(int int1)
{
    if (int1 > 0)
        return int1;
    return (-int1);
}

// float型 取绝对值函数
float abs_float(float value)
{
    if (value > 0)
    {
        return value;
    }
    return (-value);
}

// 字符串中的字符替代函数 把str字符串中所有的ch1换成ch2
void replace_char(u8 *str, u8 ch1, u8 ch2)
{
    while (*str)
    {
        if (*str == ch1)
        {
            *str = ch2;
        }
        str++;
    }
    return;
}

// 两个int变量交换
void int_exchange(int *int1, int *int2)
{
    int int_temp;
    int_temp = *int1;
    *int1 = *int2;
    *int2 = int_temp;
}

uint16_t Received_data(void) 
{
	  u16 vol;
    if (USART_RX_STA & 0x8000)     // 接收完成标志位
		{
			 uint16_t index = str_contain_str(USART_RX_BUF, (unsigned char *)"vol:");
			 if(index)
			 {
					if((u16)USART_RX_BUF[5]!=':') vol=(u16)(USART_RX_BUF[4]-'0')*10+(u16)(USART_RX_BUF[5]-'0');
				  else vol=(u16)(USART_RX_BUF[4]-'0');
				  printf("%s",USART_RX_BUF);
				  // 清空数组
					memset(USART_RX_BUF, 0, sizeof(USART_RX_BUF));
					USART_RX_STA = 0;
				  return vol;
			 }
			 else
	     {
				  printf("%s",USART_RX_BUF);
				  memset(USART_RX_BUF, 0, sizeof(USART_RX_BUF));
					USART_RX_STA = 0;
			 }
		}	 
		return 0;
}
