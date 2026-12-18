#ifndef _AUXILIARY_H_
#define _AUXILIARY_H_

#include "sys.h"
#include "usart.h"

uint16_t str_contain_str(unsigned char *str, unsigned char *str2);
int abs_int(int int1);
void selection_sort(int *a, int len);
void replace_char(u8 *str, u8 ch1, u8 ch2);
void int_exchange(int *int1, int *int2);
float abs_float(float value);

#endif