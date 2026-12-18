#ifndef APF_parallel_single_phase_spwm_18b_acc_h_
#define APF_parallel_single_phase_spwm_18b_acc_h_
#ifndef APF_parallel_single_phase_spwm_18b_acc_COMMON_INCLUDES_
#define APF_parallel_single_phase_spwm_18b_acc_COMMON_INCLUDES_
#include <stdlib.h>
#define S_FUNCTION_NAME simulink_only_sfcn
#define S_FUNCTION_LEVEL 2
#ifndef RTW_GENERATED_S_FUNCTION
#define RTW_GENERATED_S_FUNCTION
#endif
#include "rtwtypes.h"
#include "simstruc.h"
#include "fixedpoint.h"
#include "rt_nonfinite.h"
#include "math.h"
#endif
#include "APF_parallel_single_phase_spwm_18b_acc_types.h"
#include <string.h>
#include "rt_defines.h"
#include <stddef.h>
typedef struct { real_T B_3_108_832 ; real_T B_3_109_840 ; real_T B_3_110_848
; real_T B_3_111_856 ; real_T B_3_112_864 ; real_T B_3_113_872 ; real_T
B_3_114_880 ; real_T B_3_115_888 ; real_T B_3_116_896 ; real_T B_3_117_904 ;
real_T B_3_118_912 ; } B_RMS_APF_parallel_single_phase_spwm_18b_T ; typedef
struct { real_T Memory_PreviousInput ; real_T Memory_PreviousInput_g ; struct
{ real_T modelTStart ; } TransportDelay_RWORK ; struct { real_T modelTStart ;
} TransportDelay_RWORK_j ; struct { void * TUbufferPtrs [ 2 ] ; }
TransportDelay_PWORK ; struct { void * TUbufferPtrs [ 2 ] ; }
TransportDelay_PWORK_g ; int32_T RMS_sysIdxToRun ; int32_T
TmpAtomicSubsysAtSwitchInport1_sysIdxToRun ; int32_T
TmpAtomicSubsysAtSwitchInport1_sysIdxToRun_p ; struct { int_T Tail ; int_T
Head ; int_T Last ; int_T CircularBufSize ; int_T MaxNewBufSize ; }
TransportDelay_IWORK ; struct { int_T Tail ; int_T Head ; int_T Last ; int_T
CircularBufSize ; int_T MaxNewBufSize ; } TransportDelay_IWORK_l ; int8_T
RMS_SubsysRanBC ; boolean_T RMS_MODE ; char_T pad_RMS_MODE [ 2 ] ; }
DW_RMS_APF_parallel_single_phase_spwm_18b_T ; typedef struct { real_T
integrator_CSTATE_n ; real_T integrator_CSTATE_j ; }
X_RMS_APF_parallel_single_phase_spwm_18b_T ; typedef struct { real_T
integrator_CSTATE_n ; real_T integrator_CSTATE_j ; }
XDot_RMS_APF_parallel_single_phase_spwm_18b_T ; typedef struct { boolean_T
integrator_CSTATE_n ; boolean_T integrator_CSTATE_j ; }
XDis_RMS_APF_parallel_single_phase_spwm_18b_T ; typedef struct { real_T
integrator_CSTATE_n ; real_T integrator_CSTATE_j ; }
XAbsTol_RMS_APF_parallel_single_phase_spwm_18b_T ; typedef struct { real_T
integrator_CSTATE_n ; real_T integrator_CSTATE_j ; }
XPtMin_RMS_APF_parallel_single_phase_spwm_18b_T ; typedef struct { real_T
integrator_CSTATE_n ; real_T integrator_CSTATE_j ; }
XPtMax_RMS_APF_parallel_single_phase_spwm_18b_T ; typedef struct { real_T
B_5_102_784 ; real_T B_5_103_792 ; real_T B_5_104_800 ; real_T B_5_105_808 ;
real_T B_5_106_816 ; real_T B_5_107_824 ; }
B_TrueRMS_APF_parallel_single_phase_spwm_18b_T ; typedef struct { real_T
Memory_PreviousInput ; struct { real_T modelTStart ; } TransportDelay_RWORK ;
struct { void * TUbufferPtrs [ 2 ] ; } TransportDelay_PWORK ; int32_T
TrueRMS_sysIdxToRun ; int32_T TmpAtomicSubsysAtSwitchInport1_sysIdxToRun ;
struct { int_T Tail ; int_T Head ; int_T Last ; int_T CircularBufSize ; int_T
MaxNewBufSize ; } TransportDelay_IWORK ; int_T
Saturationtoavoidnegativesqrt_MODE ; int8_T TrueRMS_SubsysRanBC ; int8_T
Sqrt_DWORK1 ; boolean_T TrueRMS_MODE ; char_T pad_TrueRMS_MODE [ 5 ] ; }
DW_TrueRMS_APF_parallel_single_phase_spwm_18b_T ; typedef struct { real_T
integrator_CSTATE_g ; } X_TrueRMS_APF_parallel_single_phase_spwm_18b_T ;
typedef struct { real_T integrator_CSTATE_g ; }
XDot_TrueRMS_APF_parallel_single_phase_spwm_18b_T ; typedef struct {
boolean_T integrator_CSTATE_g ; }
XDis_TrueRMS_APF_parallel_single_phase_spwm_18b_T ; typedef struct { real_T
integrator_CSTATE_g ; } XAbsTol_TrueRMS_APF_parallel_single_phase_spwm_18b_T
; typedef struct { real_T integrator_CSTATE_g ; }
XPtMin_TrueRMS_APF_parallel_single_phase_spwm_18b_T ; typedef struct { real_T
integrator_CSTATE_g ; } XPtMax_TrueRMS_APF_parallel_single_phase_spwm_18b_T ;
typedef struct { real_T Saturationtoavoidnegativesqrt_UprLim_ZC ; real_T
Saturationtoavoidnegativesqrt_LwrLim_ZC ; }
ZCV_TrueRMS_APF_parallel_single_phase_spwm_18b_T ; typedef struct {
ZCSigState Saturationtoavoidnegativesqrt_UprLim_ZCE ; ZCSigState
Saturationtoavoidnegativesqrt_LwrLim_ZCE ; }
ZCE_TrueRMS_APF_parallel_single_phase_spwm_18b_T ; typedef struct { real_T
B_11_0_0 ; real_T B_11_1_8 [ 14 ] ; real_T B_11_15_120 [ 8 ] ; real_T
B_11_23_184 ; real_T B_11_24_192 ; real_T B_11_25_200 ; real_T B_11_26_208 ;
real_T B_11_27_216 ; real_T B_11_28_224 ; real_T B_11_29_232 ; real_T
B_11_30_240 ; real_T B_11_31_248 ; real_T B_11_32_256 ; real_T B_11_33_264 ;
real_T B_11_34_272 ; real_T B_11_35_280 ; real_T B_11_36_288 ; real_T
B_11_37_296 ; real_T B_11_38_304 ; real_T B_11_39_312 ; real_T B_11_40_320 ;
real_T B_11_41_328 ; real_T B_11_42_336 ; real_T B_11_43_344 [ 4 ] ; real_T
B_11_47_376 [ 4 ] ; real_T B_11_51_408 ; real_T B_11_52_416 ; real_T
B_11_53_424 ; real_T B_11_54_432 ; real_T B_11_55_440 ; real_T B_11_56_448 ;
real_T B_11_57_456 ; real_T B_11_58_464 ; real_T B_11_59_472 ; real_T
B_11_60_480 ; real_T B_11_61_488 ; real_T B_11_62_496 ; real_T B_11_63_504 ;
real_T B_11_64_512 ; real_T B_11_65_520 ; real_T B_11_66_528 [ 4 ] ; real_T
B_11_70_560 ; real_T B_11_71_568 ; real_T B_11_72_576 ; real_T B_11_73_584 ;
real_T B_11_74_592 ; real_T B_11_75_600 ; real_T B_11_76_608 [ 4 ] ;
boolean_T B_11_80_640 ; boolean_T B_11_81_641 ; boolean_T B_11_82_642 ;
boolean_T B_11_83_643 ; boolean_T B_11_84_644 ; char_T pad_B_11_84_644 [ 3 ]
; B_TrueRMS_APF_parallel_single_phase_spwm_18b_T TrueRMS_l ;
B_RMS_APF_parallel_single_phase_spwm_18b_T RMS_a ;
B_TrueRMS_APF_parallel_single_phase_spwm_18b_T TrueRMS ;
B_RMS_APF_parallel_single_phase_spwm_18b_T RMS ; }
B_APF_parallel_single_phase_spwm_18b_T ; typedef struct { real_T
StateSpace_DSTATE [ 4 ] ; real_T DiscreteTransferFcn2_states [ 2 ] ; real_T
UnitDelay_DSTATE [ 4 ] ; real_T IntegerDelay1_DSTATE [ 300 ] ; real_T
IntegerDelay_DSTATE [ 295 ] ; real_T UnitDelay_DSTATE_c ; real_T
Memory_PreviousInput ; struct { real_T modelTStart ; } TransportDelay_RWORK ;
struct { void * AS ; void * BS ; void * CS ; void * DS ; void * DX_COL ; void
* BD_COL ; void * TMP1 ; void * TMP2 ; void * XTMP ; void * SWITCH_STATUS ;
void * SWITCH_STATUS_INIT ; void * SW_CHG ; void * G_STATE ; void * USWLAST ;
void * XKM12 ; void * XKP12 ; void * XLAST ; void * ULAST ; void * IDX_SW_CHG
; void * Y_SWITCH ; void * SWITCH_TYPES ; void * IDX_OUT_SW ; void *
SWITCH_TOPO_SAVED_IDX ; void * SWITCH_MAP ; } StateSpace_PWORK ; void *
I_PWORK ; void * UI_in_PWORK [ 2 ] ; void * UI_load_PWORK [ 2 ] ; void *
Udc_refandUdc_PWORK ; struct { void * TUbufferPtrs [ 2 ] ; }
TransportDelay_PWORK ; void * fftthd_PWORK ; void * i_PWORK [ 3 ] ; void *
Scope_PWORK ; void * Scope1_PWORK [ 2 ] ; int32_T
TmpAtomicSubsysAtSwitchInport1_sysIdxToRun ; uint32_T m_bpIndex ; int_T
StateSpace_IWORK [ 11 ] ; struct { int_T Tail ; int_T Head ; int_T Last ;
int_T CircularBufSize ; int_T MaxNewBufSize ; } TransportDelay_IWORK ; int_T
Step5_MODE ; int8_T Sqrt_DWORK1 ; boolean_T RelationalOperator1_Mode ;
boolean_T Lg1_Mode ; boolean_T Lg2_Mode ;
DW_TrueRMS_APF_parallel_single_phase_spwm_18b_T TrueRMS_l ;
DW_RMS_APF_parallel_single_phase_spwm_18b_T RMS_a ;
DW_TrueRMS_APF_parallel_single_phase_spwm_18b_T TrueRMS ;
DW_RMS_APF_parallel_single_phase_spwm_18b_T RMS ; }
DW_APF_parallel_single_phase_spwm_18b_T ; typedef struct { real_T
StateSpace_CSTATE [ 2 ] ; real_T Integrator_CSTATE ; real_T integrator_CSTATE
; X_TrueRMS_APF_parallel_single_phase_spwm_18b_T TrueRMS_l ;
X_RMS_APF_parallel_single_phase_spwm_18b_T RMS_a ;
X_TrueRMS_APF_parallel_single_phase_spwm_18b_T TrueRMS ;
X_RMS_APF_parallel_single_phase_spwm_18b_T RMS ; }
X_APF_parallel_single_phase_spwm_18b_T ; typedef struct { real_T
StateSpace_CSTATE [ 2 ] ; real_T Integrator_CSTATE ; real_T integrator_CSTATE
; XDot_TrueRMS_APF_parallel_single_phase_spwm_18b_T TrueRMS_l ;
XDot_RMS_APF_parallel_single_phase_spwm_18b_T RMS_a ;
XDot_TrueRMS_APF_parallel_single_phase_spwm_18b_T TrueRMS ;
XDot_RMS_APF_parallel_single_phase_spwm_18b_T RMS ; }
XDot_APF_parallel_single_phase_spwm_18b_T ; typedef struct { boolean_T
StateSpace_CSTATE [ 2 ] ; boolean_T Integrator_CSTATE ; boolean_T
integrator_CSTATE ; XDis_TrueRMS_APF_parallel_single_phase_spwm_18b_T
TrueRMS_l ; XDis_RMS_APF_parallel_single_phase_spwm_18b_T RMS_a ;
XDis_TrueRMS_APF_parallel_single_phase_spwm_18b_T TrueRMS ;
XDis_RMS_APF_parallel_single_phase_spwm_18b_T RMS ; }
XDis_APF_parallel_single_phase_spwm_18b_T ; typedef struct { real_T
StateSpace_CSTATE [ 2 ] ; real_T Integrator_CSTATE ; real_T integrator_CSTATE
; XAbsTol_TrueRMS_APF_parallel_single_phase_spwm_18b_T TrueRMS_l ;
XAbsTol_RMS_APF_parallel_single_phase_spwm_18b_T RMS_a ;
XAbsTol_TrueRMS_APF_parallel_single_phase_spwm_18b_T TrueRMS ;
XAbsTol_RMS_APF_parallel_single_phase_spwm_18b_T RMS ; }
CStateAbsTol_APF_parallel_single_phase_spwm_18b_T ; typedef struct { real_T
StateSpace_CSTATE [ 2 ] ; real_T Integrator_CSTATE ; real_T integrator_CSTATE
; XPtMin_TrueRMS_APF_parallel_single_phase_spwm_18b_T TrueRMS_l ;
XPtMin_RMS_APF_parallel_single_phase_spwm_18b_T RMS_a ;
XPtMin_TrueRMS_APF_parallel_single_phase_spwm_18b_T TrueRMS ;
XPtMin_RMS_APF_parallel_single_phase_spwm_18b_T RMS ; }
CXPtMin_APF_parallel_single_phase_spwm_18b_T ; typedef struct { real_T
StateSpace_CSTATE [ 2 ] ; real_T Integrator_CSTATE ; real_T integrator_CSTATE
; XPtMax_TrueRMS_APF_parallel_single_phase_spwm_18b_T TrueRMS_l ;
XPtMax_RMS_APF_parallel_single_phase_spwm_18b_T RMS_a ;
XPtMax_TrueRMS_APF_parallel_single_phase_spwm_18b_T TrueRMS ;
XPtMax_RMS_APF_parallel_single_phase_spwm_18b_T RMS ; }
CXPtMax_APF_parallel_single_phase_spwm_18b_T ; typedef struct { real_T
Step5_StepTime_ZC ; real_T RelationalOperator1_RelopInput_ZC ; real_T
Lg1_RelopInput_ZC ; real_T Lg2_RelopInput_ZC ;
ZCV_TrueRMS_APF_parallel_single_phase_spwm_18b_T TrueRMS_l ;
ZCV_TrueRMS_APF_parallel_single_phase_spwm_18b_T TrueRMS ; }
ZCV_APF_parallel_single_phase_spwm_18b_T ; typedef struct { ZCSigState
Step5_StepTime_ZCE ; ZCSigState RelationalOperator1_RelopInput_ZCE ;
ZCSigState Lg1_RelopInput_ZCE ; ZCSigState Lg2_RelopInput_ZCE ;
ZCE_TrueRMS_APF_parallel_single_phase_spwm_18b_T TrueRMS_l ;
ZCE_TrueRMS_APF_parallel_single_phase_spwm_18b_T TrueRMS ; }
PrevZCX_APF_parallel_single_phase_spwm_18b_T ; struct
P_RMS_APF_parallel_single_phase_spwm_18b_T_ { real_T P_0 ; real_T P_1 ;
real_T P_2 ; real_T P_3 ; real_T P_4 ; real_T P_5 ; real_T P_6 ; real_T P_7 ;
real_T P_8 ; real_T P_9 ; real_T P_10 ; real_T P_11 ; real_T P_12 ; real_T
P_13 ; real_T P_14 ; real_T P_15 ; real_T P_16 ; real_T P_17 ; real_T P_18 ;
real_T P_19 ; real_T P_20 ; real_T P_21 ; } ; struct
P_TrueRMS_APF_parallel_single_phase_spwm_18b_T_ { real_T P_0 ; real_T P_1 ;
real_T P_2 ; real_T P_3 ; real_T P_4 ; real_T P_5 ; real_T P_6 ; real_T P_7 ;
real_T P_8 ; } ; struct P_APF_parallel_single_phase_spwm_18b_T_ { real_T P_0
; real_T P_1 ; real_T P_2 ; real_T P_3 ; real_T P_4 ; real_T P_5 [ 2 ] ;
real_T P_6 [ 16 ] ; real_T P_7 [ 2 ] ; real_T P_8 [ 36 ] ; real_T P_9 [ 2 ] ;
real_T P_10 [ 56 ] ; real_T P_11 [ 2 ] ; real_T P_12 [ 126 ] ; real_T P_13 [
2 ] ; real_T P_14 [ 4 ] ; real_T P_15 [ 3 ] ; real_T P_16 ; real_T P_17 ;
real_T P_18 ; real_T P_19 ; real_T P_20 ; real_T P_21 ; real_T P_22 ; real_T
P_23 ; real_T P_24 ; real_T P_25 ; real_T P_26 ; real_T P_27 ; real_T P_28 ;
real_T P_29 ; real_T P_30 ; real_T P_31 ; real_T P_32 ; real_T P_33 ; real_T
P_34 [ 2 ] ; real_T P_35 [ 3 ] ; real_T P_36 ; real_T P_37 ; real_T P_38 ;
real_T P_39 ; real_T P_40 ; real_T P_41 ; real_T P_42 [ 3 ] ; real_T P_43 [ 3
] ; real_T P_44 ; real_T P_45 ; real_T P_46 ; real_T P_47 ; real_T P_48 ;
real_T P_49 ; real_T P_50 ; real_T P_51 ; real_T P_52 ; real_T P_53 ; real_T
P_54 ; real_T P_55 ; real_T P_56 ; real_T P_57 ; real_T P_58 ; real_T P_59 ;
real_T P_60 ; real_T P_61 ; real_T P_62 ; real_T P_63 ; real_T P_64 ; real_T
P_65 ; real_T P_66 ; real_T P_67 ; real_T P_68 [ 4 ] ; real_T P_69 ; real_T
P_70 ; real_T P_71 ; real_T P_72 ; real_T P_73 ; real_T P_74 ; real_T P_75 ;
real_T P_76 ; real_T P_77 [ 4 ] ; uint32_T P_78 [ 3 ] ; uint32_T P_79 [ 3 ] ;
uint32_T P_80 ; uint32_T P_81 [ 2 ] ; uint32_T P_82 ; uint32_T P_83 [ 3 ] ;
char_T pad_P_83 [ 4 ] ; P_TrueRMS_APF_parallel_single_phase_spwm_18b_T
TrueRMS_l ; P_RMS_APF_parallel_single_phase_spwm_18b_T RMS_a ;
P_TrueRMS_APF_parallel_single_phase_spwm_18b_T TrueRMS ;
P_RMS_APF_parallel_single_phase_spwm_18b_T RMS ; } ; extern
P_APF_parallel_single_phase_spwm_18b_T
APF_parallel_single_phase_spwm_18b_rtDefaultP ;
#endif
