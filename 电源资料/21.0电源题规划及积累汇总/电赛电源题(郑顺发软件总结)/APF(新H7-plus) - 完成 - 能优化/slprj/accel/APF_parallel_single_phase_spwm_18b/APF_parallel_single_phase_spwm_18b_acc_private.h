#ifndef APF_parallel_single_phase_spwm_18b_acc_private_h_
#define APF_parallel_single_phase_spwm_18b_acc_private_h_
#include "rtwtypes.h"
#include "multiword_types.h"
#include <stddef.h>
#include <float.h>
#include "mwmathutil.h"
#include "APF_parallel_single_phase_spwm_18b_acc.h"
#include "APF_parallel_single_phase_spwm_18b_acc_types.h"
#if !defined(ss_VALIDATE_MEMORY)
#define ss_VALIDATE_MEMORY(S, ptr)     if(!(ptr)) {\
    ssSetErrorStatus(S, RT_MEMORY_ALLOCATION_ERROR);\
    }
#endif
#if !defined(rt_FREE)
#if !defined(_WIN32)
#define rt_FREE(ptr)     if((ptr) != (NULL)) {\
    free((ptr));\
    (ptr) = (NULL);\
    }
#else
#define rt_FREE(ptr)     if((ptr) != (NULL)) {\
    free((void *)(ptr));\
    (ptr) = (NULL);\
    }
#endif
#endif
#ifndef __RTW_UTFREE__
extern void * utMalloc ( size_t ) ; extern void utFree ( void * ) ;
#endif
boolean_T APF_parallel_single_phase_spwm_18b_acc_rt_TDelayUpdateTailOrGrowBuf
( int_T * bufSzPtr , int_T * tailPtr , int_T * headPtr , int_T * lastPtr ,
real_T tMinusDelay , real_T * * uBufPtr , boolean_T isfixedbuf , boolean_T
istransportdelay , int_T * maxNewBufSzPtr ) ; real_T
APF_parallel_single_phase_spwm_18b_acc_rt_TDelayInterpolate ( real_T
tMinusDelay , real_T tStart , real_T * uBuf , int_T bufSz , int_T * lastIdx ,
int_T oldestIdx , int_T newIdx , real_T initOutput , boolean_T discrete ,
boolean_T minorStepAndTAtLastMajorOutput ) ; extern real_T look1_pbinlxpw ( real_T u0 , const real_T bp0 [ ] , const real_T table [ ] , uint32_T prevIndex [ ] , uint32_T maxIndex ) ; void APF_parallel_single_phase_spwm_18b_RMS_Init ( SimStruct * S , B_RMS_APF_parallel_single_phase_spwm_18b_T * localB , DW_RMS_APF_parallel_single_phase_spwm_18b_T * localDW , P_RMS_APF_parallel_single_phase_spwm_18b_T * localP , X_RMS_APF_parallel_single_phase_spwm_18b_T * localX ) ; void APF_parallel_single_phase_spwm_18b_RMS_Deriv ( SimStruct * S , B_RMS_APF_parallel_single_phase_spwm_18b_T * localB , DW_RMS_APF_parallel_single_phase_spwm_18b_T * localDW , XDot_RMS_APF_parallel_single_phase_spwm_18b_T * localXdot ) ; void APF_parallel_single_phase_spwm_18b_RMS_Disable ( SimStruct * S , DW_RMS_APF_parallel_single_phase_spwm_18b_T * localDW ) ; void APF_parallel_single_phase_spwm_18b_RMS_Update ( SimStruct * S , B_RMS_APF_parallel_single_phase_spwm_18b_T * localB , DW_RMS_APF_parallel_single_phase_spwm_18b_T * localDW , P_RMS_APF_parallel_single_phase_spwm_18b_T * localP ) ; void APF_parallel_single_phase_spwm_18b_RMS ( SimStruct * S , boolean_T rtu_Enable , real_T rtu_In , B_RMS_APF_parallel_single_phase_spwm_18b_T * localB , DW_RMS_APF_parallel_single_phase_spwm_18b_T * localDW , P_RMS_APF_parallel_single_phase_spwm_18b_T * localP , X_RMS_APF_parallel_single_phase_spwm_18b_T * localX , XDis_RMS_APF_parallel_single_phase_spwm_18b_T * localXdis ) ; void APF_parallel_single_phase_spwm_18b_TrueRMS_Init ( SimStruct * S , B_TrueRMS_APF_parallel_single_phase_spwm_18b_T * localB , DW_TrueRMS_APF_parallel_single_phase_spwm_18b_T * localDW , P_TrueRMS_APF_parallel_single_phase_spwm_18b_T * localP , X_TrueRMS_APF_parallel_single_phase_spwm_18b_T * localX ) ; void APF_parallel_single_phase_spwm_18b_TrueRMS_Deriv ( SimStruct * S , B_TrueRMS_APF_parallel_single_phase_spwm_18b_T * localB , DW_TrueRMS_APF_parallel_single_phase_spwm_18b_T * localDW , XDot_TrueRMS_APF_parallel_single_phase_spwm_18b_T * localXdot ) ; void APF_parallel_single_phase_spwm_18b_TrueRMS_ZC ( SimStruct * S , B_TrueRMS_APF_parallel_single_phase_spwm_18b_T * localB , DW_TrueRMS_APF_parallel_single_phase_spwm_18b_T * localDW , P_TrueRMS_APF_parallel_single_phase_spwm_18b_T * localP , ZCV_TrueRMS_APF_parallel_single_phase_spwm_18b_T * localZCSV ) ; void APF_parallel_single_phase_spwm_18b_TrueRMS_Disable ( SimStruct * S , DW_TrueRMS_APF_parallel_single_phase_spwm_18b_T * localDW ) ; void APF_parallel_single_phase_spwm_18b_TrueRMS_Update ( SimStruct * S , B_TrueRMS_APF_parallel_single_phase_spwm_18b_T * localB , DW_TrueRMS_APF_parallel_single_phase_spwm_18b_T * localDW , P_TrueRMS_APF_parallel_single_phase_spwm_18b_T * localP ) ; void APF_parallel_single_phase_spwm_18b_TrueRMS ( SimStruct * S , boolean_T rtu_Enable , real_T rtu_In , B_TrueRMS_APF_parallel_single_phase_spwm_18b_T * localB , DW_TrueRMS_APF_parallel_single_phase_spwm_18b_T * localDW , P_TrueRMS_APF_parallel_single_phase_spwm_18b_T * localP , X_TrueRMS_APF_parallel_single_phase_spwm_18b_T * localX , XDis_TrueRMS_APF_parallel_single_phase_spwm_18b_T * localXdis ) ; void APF_parallel_single_phase_spwm_18b_RMS_Term ( SimStruct * const S ) ; void APF_parallel_single_phase_spwm_18b_TrueRMS_Term ( SimStruct * const S ) ;
#endif
