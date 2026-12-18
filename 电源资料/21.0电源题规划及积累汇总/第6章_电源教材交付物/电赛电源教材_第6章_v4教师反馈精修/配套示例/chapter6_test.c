/* 电赛电源教材 第6章 C11 计算例程校验。仅在主机上运行，不连接硬件。 */
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <math.h>
#include "chapter6_pwm.c"
#include "chapter6_adc.c"
unsigned cases = 0;
#define CHECK(expr) do { ++cases; if (!(expr)) {fprintf(stderr,"line %d: %s\n",__LINE__,#expr);return 1;} } while(0)
int main(void)
{
    uint16_t arr = 0;
    uint8_t dtg = 0;
    CHECK(tim_check(200000000U,50000,0,4,300,&arr,&dtg) && arr==2000 && dtg==15);
    CHECK(tim_check(200000000U,50000,0,4,301,&arr,&dtg) && arr==2000 && dtg==16);
    CHECK(tim_check(200000000U,50000,0,4,2540,&arr,&dtg) && dtg==127);
    CHECK(!tim_check(200000000U,50000,0,4,2541,&arr,&dtg));
    CHECK(!tim_check(200000000U,50000,0,4,0,&arr,&dtg));
    CHECK(!tim_check(200000000U,50000,0,3,30,&arr,&dtg));
    CHECK(!tim_check(200000000U,0,0,4,300,&arr,&dtg));
    CHECK(!tim_check(0,50000,0,4,300,&arr,&dtg));
    CHECK(!tim_check(200000000U,50001,0,4,300,&arr,&dtg));
    CHECK(!tim_check(200000000U,1,0,4,300,&arr,&dtg));
    CHECK(!tim_check(200000000U,50000,0,4,300,NULL,&dtg));
    CHECK(!tim_check(200000000U,50000,0,4,300,&arr,NULL));
    CHECK(!tim_check(UINT32_MAX,UINT32_MAX,UINT16_MAX,1,UINT32_MAX,&arr,&dtg));
    CHECK(!tim_check(200000000U,2000000,0,1,250,&arr,&dtg));
    CHECK(tim_check(200000000U,50000,1,1,100,&arr,&dtg) && arr==1000 && dtg==20);
    uint16_t zz[256];
    float y=0;
    for(unsigned i=0;i<256;i++)zz[i]=2048;
    CHECK(current_12b(zz,2730,2,2389,20,&y)&&fabsf(y-1)<1e-6f);
    CHECK(current_12b(zz,2730,2,1707,20,&y)&&fabsf(y+1)<1e-6f);
    CHECK(current_12b(zz,1366,2,1707,20,&y)&&fabsf(y-1)<1e-6f);
    CHECK(current_12b(zz,2730,2,2048,20,&y)&&y==0.0f);
    CHECK(!current_12b(zz,2048,2,2389,20,&y));
    CHECK(!current_12b(zz,2049,2,2389,20,&y));
    CHECK(!current_12b(zz,2730,2,4095,20,&y));
    CHECK(!current_12b(zz,2730,2,0,20,&y));
    CHECK(!current_12b(zz,4095,2,2389,20,&y));
    CHECK(!current_12b(zz,0,2,2389,20,&y));
    CHECK(!current_12b(zz,2730,0,2389,20,&y));
    CHECK(!current_12b(zz,2730,NAN,2389,20,&y));
    CHECK(!current_12b(zz,2730,2,2389,-1,&y));
    CHECK(!current_12b(zz,2730,2,2389,NAN,&y));
    CHECK(!current_12b(NULL,2730,2,2389,20,&y));
    CHECK(!current_12b(zz,2730,2,2389,20,NULL));
    zz[100]=4095;
    CHECK(!current_12b(zz,2730,2,2389,20,&y));
    zz[100]=0;
    CHECK(!current_12b(zz,2730,2,2389,20,&y));
    for(unsigned i=0;i<256;i++)zz[i]=2048+(i%2);
    CHECK(current_12b(zz,2730,2,2389,20,&y)&&fabsf(y-681.0f/681.5f)<1e-6f);
    printf("%u checks passed\n",cases);
    return 0;
}

