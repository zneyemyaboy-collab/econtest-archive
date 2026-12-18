#ifndef __NEWPRINTF_H
#define __NEWPRINTF_H

#include "ti_msp_dl_config.h"
#include "stdio.h"
#include "string.h"
int fputc(int ch, FILE *f);
int fputs(const char* restrict s, FILE* restrict stream);
int puts(const char* _ptr);
#endif 