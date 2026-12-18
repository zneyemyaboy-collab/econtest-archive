#ifndef G474_EDC_TMPLATE_SIMPLE_LP_H
#define G474_EDC_TMPLATE_SIMPLE_LP_H

#include "main.h"

#define LP(tao) {0.f, tao}

typedef struct {
   float out;
   float tao;
} hLP_Filter;

void LP_Run(hLP_Filter *h, float inp);

#endif
