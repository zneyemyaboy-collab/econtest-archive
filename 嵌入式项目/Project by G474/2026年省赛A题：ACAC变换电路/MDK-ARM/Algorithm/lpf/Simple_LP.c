#include "Simple_LP.h"

/* 注：原实现带 inline 关键字——.c 内 inline + .h 外部声明在 C99 下
 * 链接行为依赖编译器（ARMCC 能过，GCC 可能报未定义引用），已去掉。 */
void LP_Run(hLP_Filter *h, float inp)
{
    h->out = h->out * h->tao + (1 - h->tao) * inp;
}

void BlockAvg_Run(hBlockAvg *h, float inp)
{
    h->sum += inp;
    h->cnt++;
    if (h->cnt >= h->N)
    {
        h->out = h->sum / (float)h->N;
        h->sum = 0.0f;
        h->cnt = 0U;
    }
}
