#include "Simple_LP.h"

inline void LP_Run(hLP_Filter *h, float inp)
{
    h->out = h->out * h->tao + (1 - h->tao) * inp;
}
