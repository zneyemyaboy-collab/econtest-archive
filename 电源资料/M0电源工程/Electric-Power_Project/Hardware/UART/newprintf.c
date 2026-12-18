#include "newprintf.h"
#include "stdio.h"
#include "string.h"
/*重定向printf便于调试串口*/
// 重定向fputc函数
int fputc(int ch, FILE *f)

{
        DL_UART_transmitDataBlocking(UART_0_INST, ch);
        return (ch);
}
// 重定向fputs函数
int fputs(const char* restrict s, FILE* restrict stream)
 {
    uint16_t i,len;
    len = strlen(s);
    for(i=0;i<len;i++)
    {
        DL_UART_transmitDataBlocking(UART_0_INST, s[i]);
    }
    return len;
}
// 重定向puts函数
int puts(const char* _ptr)
{
    int count = fputs(_ptr,stdout);
    count += fputs("\n",stdout);
    return count;
}
