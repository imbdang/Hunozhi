/**
 * @file ci13lc_epwm.h
 * @brief  EPWMdriver file
 * @version 0.1
 * @date 2023-07-20
 *
 * @copyright Copyright (c) 2023  Chipintelli Technology Co., Ltd.
 *
 */

#ifndef _CI13LC_EPWM_H
#define _CI13LC_EPWM_H

#ifdef __cplusplus
 extern "C" {
#endif 
#include "ci_system.h"

/*Interrupt enable selection*/
typedef enum
{
    EPWM_TZINT_CBC = 1, /*CBC interruption, continuous braking, the brake signal will not be cleared automatically*/
    EPWM_TZINT_OST = 2, /*One-shot interrupt, single-point braking, the braking signal remains for one cycle and is automatically cleared*/
}EPWM_TZINTx;

/*Interrupt clear selection*/
typedef enum
{
    EPWM_TZCLR_INT = 0, /*EPWM interrupt*/ 
    EPWM_TZCLR_CBC = 1, /*CBC outage*/
    EPWM_TZCLR_OST = 2, /*one-shot interrupt*/
}EPWM_TZCLRx;

/*The behavior of the counter when it completes one cycle*/
typedef enum
{
    /*Stop counting*/
    EPWM_FREESOFT_STOP               = 0,
    /*Incremental mode, stops when counter = period(TBPRD). Decrement and increase/decrease modes, stop when counter = 0*/ 
    EPWM_FREESOFT_STOP_TBPRD_ZERO    = 1,
    /*continue running*/  
    EPWM_FREESOFT_CONTINUE           = 2, 
}EPWM_FREESOFTx;

/*Select the counting direction of the counter after the synchronization signal is valid, or the software forces synchronization, or TBPHS is refreshed.*/
/*(It is only useful when the counter runs in increase and decrease mode)*/
typedef enum
{
    EPWM_PHSDIR_DEC = 0, /*Decreasing mode*/
    EPWM_PHSDIR_INC = 1, /*incremental mode*/
}EPWM_PHSDIRx;

/* Counter counting base clock TBCLK frequency division parameter, TBCLK = HCLK / CLKDIV */
typedef enum
{
    EPWM_CLKDIV1   = 0,
    EPWM_CLKDIV2   = 1,
    EPWM_CLKDIV4   = 2,
    EPWM_CLKDIV8   = 3,
    EPWM_CLKDIV16  = 4,
    EPWM_CLKDIV32  = 5,
    EPWM_CLKDIV64  = 6,
    EPWM_CLKDIV128 = 7,
}EPWM_CLKDIVx;

/* Counter count enable */
typedef enum
{
    EPWM_CNTEN_STOP=0,
    EPWM_CNTEN_ENABLE=1,
}EPWM_CNTENx;

/*Software forced synchronization control*/
typedef enum
{
    EPWM_SWFSYNC_NOSYNC = 0,
    EPWM_SWFSYNC_SYNC   = 1,
}EPWM_SWFSYNCx;

/*Synchronous signal output control*/
typedef enum
{
    EPWM_SYNCOSEL_EPWMxSYNCI = 0, /*Equal to EPWMxSYNCI*/
    EPWM_SYNCOSEL_ZERO       = 1, /*counter = ZERO*/
    EPWM_SYNCOSEL_CMPB       = 2, /*counter = CMPB*/
    EPWM_SYNCOSEL_NOSYN      = 3, /*No synchronization signal is output*/
}EPWM_SYNCOSELx;

/*Whether the cycle control direct register obtains the TBPRD register value*/
typedef enum
{
    EPWM_PRDLD_ZERO = 0, /*When the counter is ZERO, the value of TBPRD can only be obtained by controlling the direct register.*/
    EPWM_PRDLD_FREE = 1, /*The cycle control direct register can obtain the value of TBPRD at any time*/
}EPWM_PRDLDx;

/*TBPHS is assigned to counter enable*/
typedef enum
{
    EPWM_PHSEN_INVALID   = 0, /*Disable TBPHS from being assigned to counter*/
    EPWM_PHSEN_SYNCVALID = 1, /*When EPWMxSYNCI is valid or software forces synchronization, assign TBPHS to counter*/
}EPWM_PHSENx;

/*Counter counter counting method*/
typedef enum
{
    EPWM_CTRMODE_INC     = 0, /*incremental mode*/
    EPWM_CTRMODE_DEC     = 1, /*Decreasing mode*/
    EPWM_CTRMODE_INC_DEC = 2, /*increase/decrease mode*/
    EPWM_CTRMODE_STOP    = 3, /*Stop counting*/
}EPWM_CTRMODEx;

typedef struct
{
    EPWM_FREESOFTx FREESOFT;
    EPWM_PHSDIRx PHSDIR;
    EPWM_CLKDIVx CLKDIV;
    EPWM_CNTENx CNTEN;
    EPWM_SWFSYNCx SWFSNC;
    EPWM_SYNCOSELx SYNCOSEL; 
    EPWM_PRDLDx PRDLD;
    EPWM_PHSENx PHSEN;
    EPWM_CTRMODEx CTRMODE;    
}epwm_tbctl_init_t;

/*CMPA, CMPB register mode selection*/
typedef enum
{
    EPWM_SHDWABMODE_DIRECT   = 0, /*In indirect mode, the values written to CMPA and CMPB will not be immediately given to the direct registers.*/
    EPWM_SHDWABMODE_INDIRECT = 1, /*In direct mode, the values written to CMPA and CMPB take effect immediately in the direct registers.*/
}EPWM_SHDWABMODEx;

/*When to get the value of CMPA or CMPB (valid when SHDWBMODE = 0, that is, indirect mode)*/
typedef enum
{
    EPWM_LOADABMODE_ZERO     = 0, /*when counter = ZERO*/
    EPWM_LOADABMODE_PRD      = 1, /*when counter = PRD*/
    EPWM_LOADABMODE_ZERO_PRD = 2, /*when counter = ZERO or counter = PRD*/
    EPWM_LOADABMODE_NONE     = 3, /*never*/
}EPWM_LOADABMODEx;

typedef struct
{
    EPWM_SHDWABMODEx SHDWBMODE;
    EPWM_SHDWABMODEx SHDWAMODE;
    EPWM_LOADABMODEx LOADBMODE;
    EPWM_LOADABMODEx LOADAMODE;
}epwm_cmpctrl_init_t;

/*Operation of EPWMx output*/
typedef enum
{
    EPWM_OUT_NONE = 0, /*No action*/
    EPWM_OUT_LOW  = 1, /*set low*/
    EPWM_OUT_HIGH = 2, /*set high*/
    EPWM_OUT_EDG  = 3, /*flip*/
}EPWM_OUTx;

typedef struct
{
    EPWM_OUTx CBD; /*When the counter = CMPB, the operation of the EPWMx output during the decrement phase*/
    EPWM_OUTx CBU; /*When the counter = CMPB, the operation of EPWMx output during the increment phase*/
    EPWM_OUTx CAD; /*When the counter = CMPA, the operation of the EPWMx output during the decrement phase*/
    EPWM_OUTx CAU; /*When the counter = CMPA, the operation of EPWMx output during the increment phase*/
    EPWM_OUTx PRD; /*When counter=TBBPRD, the operation of EPWMx output*/
    EPWM_OUTx ZRO; /*When counter=ZERO, the operation of EPWMx output*/
}epwm_aqctlx_init_t;

/*When does AQSFRC assign value to AQSFRC direct register and take effect?*/
typedef enum
{
    EPWM_RLDCSF_ZERO        = 0, /*When counter = ZERO*/
    EPWM_RLDCSF_PRD         = 1, /*when counter = PRD*/
    EPWM_RLDCSF_ZERO_PDR    = 2, /*when counter = ZERO or counter = PRD*/
    EPWM_RLDCSF_IMMEDIATELY = 3, /*Direct assignment takes effect immediately*/
}EPWM_RLDCSFx;

/*Software forced control of EPWMA or EPWMB*/
typedef enum
{
    EPWM_OTSFAB_NONE  = 0, /*No action*/
    EPWM_OTSFAB_FORCE = 1, /*Generate software forced signal*/
}EPWM_OTSFABx;

/*Select the operation after the software force signal is generated*/
typedef enum
{
    EPWM_ACTSFAB_NONE = 0,  /*No action*/
    EPWM_ACTSFAB_LOW  = 1,  /*set low*/
    EPWM_ACTSFAB_HIGH = 2,  /*set high*/
    EPWM_ACTSFAB_EDG  = 3,  /*flip*/  
}EPWM_ACTSFABx;

typedef struct
{
    EPWM_RLDCSFx RLDCSF;
    EPWM_OTSFABx OTSFB;
    EPWM_ACTSFABx ACTSFB;    
    EPWM_OTSFABx OTSFA;
    EPWM_ACTSFABx ACTSFA;
}epwm_aqsfrc_init_t;

/*Software forced control of EPWMxA or EPWMxA*/
typedef enum
{
    EPWM_CSFAB_NONE     =0, /*No action*/
    EPWM_CSFAB_LOW      =1, /*set low*/
    EPWM_CSFAB_HIGH     =2, /*set high*/
    EPWM_CSFAB_INVALID  =3, /*Software force is invalid*/
}EPWM_CSFABx;

typedef struct
{
    EPWM_CSFABx CSFB;
    EPWM_CSFABx CSFA;
}epwm_aqcsfrc_init_t;

/*dead-band input mode selection*/
typedef enum
{
    EPWM_IN_MODE_EPWMxA_FALLING_A_RISING = 0, /*EPWMxA rising and falling edges are delayed*/
    EPWM_IN_MODE_EPWMxA_FALLING_B_RISING = 1, /*EPWMxB rising edge delay, EPWMxB falling edge delay*/
    EPWM_IN_MODE_EPWMxB_FALLING_A_RISING = 2, /*EPWMxA rising edge delay, EPWMxB falling edge delay*/
    EPWM_IN_MODE_EPWMxB_FALLING_B_RISING = 0, /*EPWMxB rising and falling edges are delayed*/
}EPWM_IN_MODEx;

/*polarity selection*/
typedef enum
{
    EPWM_POLSEL_NOOPPOSITEEPWMxAB = 0, /*EPWMxA and EPWMxB are not reversed*/
    EPWM_POLSEL_OPPOSITEEPWMxA    = 1, /*EPWMxA reverse*/
    EPWM_POLSEL_OPPOSITEEPWMxB    = 2, /*EPWMxB reverse*/
    EPWM_POLSEL_OPPOSITEEPWMxAB   = 3, /*EPWMxA and EPWMxB are both reverse*/
}EPWM_POLSELx;

/*Dead-band output mode selection, EPWMxA, EPWMxB*/
typedef enum
{
    EPWM_OUT_MODE_CLOSE         = 0, /*Turn off all delay functions*/
    EPWM_OUT_MODE_FALLING       = 1, /*Turn off the rising edge delay function*/
    EPWM_OUT_MODE_RISING        = 2, /*Turn off falling edge delay function*/
    EPWM_OUT_MODE_FALLINGRISING = 3, /*Turn on the falling edge and falling edge delay functions at the same time*/
}EPWM_OUT_MODEx;

typedef struct
{
    EPWM_IN_MODEx IN_MODE;
    EPWM_POLSELx POLSEL;
    EPWM_OUT_MODEx OUT_MODE;
}epwm_dbctl_init_t;

/*Brake mode*/
typedef enum
{
    EPWM_MODE_IMMEDIATELY = 0, /*Brake immediately*/
    EPWM_MODE_CTRZERO     = 1, /*Wait for CTR = 0 to brake*/
}EPWM_MODEx;

/*Controls the switch of each brake signal. Once triggered, it will continue until the user clears the TZCLR register.*/
typedef enum
{
    EPWM_TZx_n_CLOSE = 0, /*Turn off TZx_n as One-Shot signal*/
    EPWM_TZx_n_OPEN  = 1, /*Turn on TZx_n as One-Shot signal*/
}EPWM_TZx_n;

typedef struct
{
    EPWM_TZx_n TZx_CBC[7];
    EPWM_MODEx CBCMOD;   /*Cycle-by-Cycle (CBC) braking mode*/
    EPWM_TZx_n TZx_OSHT[7];
    EPWM_MODEx OSHTMOD;  /*One-Shot (OSHT) braking mode*/
}epwm_tzsel_init_t;

// typedef enum
// {
//     EPWM_TZn_EN_DISABLE =0,
//     EPWM_TZn_EN_ENABLE  =1,
// }EPWM_TZn_ENx;

// typedef enum
// {
//     EPWM_TZn_SEL_HIGH   =0,
//     EPWM_TZn_SEL_LOW    =1,
// }EPWM_TZn_SELx;

/*When the brake command arrives, the action on the EPWMxA and EPWMxB outputs*/
typedef enum
{
    EPWM_TZx_HIGHZ  =0,  /*High resistance state*/
    EPWM_TZx_HIGH   =1,  /*set high*/
    EPWM_TZx_LOW    =2,  /*set low*/
    EPWM_TZx_NONE   =3,  /*No action*/
}EPWM_TZABx;

typedef struct
{
    // EPWM_TZn_ENx TZn_EN[7];
    // EPWM_TZn_SELx TZn_SEL[7]; 
    EPWM_TZABx TZB;
    EPWM_TZABx TZA;
}epwm_tzctl_init_t;

/*EPWMxSOCA, EPWMxSOCB control ADC enable*/
typedef enum
{
    EPWM_SOCABEN_DISABLE    =0,
    EPWM_SOCABEN_ENABLE     =1,
}EPWM_SOCABENx;

typedef enum
{
    EPWM_SOCA=0,
    EPWM_SOCB=1,
}EPWM_SOCx;

/*When do EPWMxSOCA and EPWMxSOCB generate pulses?*/
typedef enum
{
    EPWM_SOCABSEL_ZERO      = 0x1, /*time-base count value equals 0*/
    EPWM_SOCABSEL_PRD       = 0x2, /*time-base count value equals PRD*/
    EPWM_SOCABSEL_ZERO_PRD  = 0x3, /*time-base count value equals 0 or PRD*/
    EPWM_SOCABSEL_CMPAINC   = 0x4, /*The time-base count value is equal to CMPA and is incremented*/
    EPWM_SOCABSEL_CMPADEC   = 0x5, /*The time-base count value is equal to CMPA and decrements*/
    EPWM_SOCABSEL_CMPBINC   = 0x6, /*The time-base count value is equal to CMPB and is incremented*/
    EPWM_SOCABSEL_CMPBDEC   = 0x7, /*The time-base count value is equal to CMPB and decrements*/
    EPWM_SOCABSEL_CPR1INC   = 0x8, /*The time-base count value is equal to CPR1 and is incremented*/
    EPWM_SOCABSEL_CPR1DEC   = 0x9, /*The time-base count value is equal to CPR1 and decremented*/
    EPWM_SOCABSEL_CPR2INC   = 0xA, /*The time-base count value is equal to CPR2 and is incremented*/
    EPWM_SOCABSEL_CPR2DEC   = 0xB, /*The time-base count value is equal to CPR2 and decremented*/
}EPWM_SOCABSELx;

/*ePWM interrupt enable*/
typedef enum
{
    EPWM_INTEN_DISABLE  =0,
    EPWM_INTEN_ENABLE   =1,
}EPWM_INTENx;

/*When does the ePWM interrupt occur?*/
typedef enum
{
    EPWM_INTSEL_ZERO     = 1, /*time-base count value equals 0*/
    EPWM_INTSEL_PRD      = 2, /*time-base count value equals PRD*/
    EPWM_INTSEL_ZERO_PRD = 3, /*time-base count value equals 0 or PRD*/
    EPWM_INTSEL_CMPAINC  = 4, /*The time-base count value is equal to CMPA and is incremented*/
    EPWM_INTSEL_CMPADEC  = 5, /*The time-base count value is equal to CMPA and decrements*/
    EPWM_INTSEL_CMPBINC  = 6, /*The time-base count value is equal to CMPB and is incremented*/
    EPWM_INTSEL_CMPBDEC  = 7, /*The time-base count value is equal to CMPB and decrements*/
}EPWM_INTSELx;

typedef struct
{
    EPWM_SOCABENx SOCBEN;
    EPWM_SOCABSELx SOCBSEL;  
    EPWM_SOCABENx SOCAEN;
    EPWM_SOCABSELx SOCASEL;
    EPWM_INTENx INTEN;
    EPWM_INTSELx INTSEL;
}epwm_etsel_init_t;

/*event counter*/
typedef enum
{
    EPWM_INT_SOCABCNT_0 = 0,
    EPWM_INT_SOCABCNT_1 = 1,
    EPWM_INT_SOCABCNT_2 = 2,
    EPWM_INT_SOCABCNT_3 = 3,
}EPWM_INT_SOCABCNTx;

/*Set how many ETSEL[SOCASEL] events trigger an ADC*/
typedef enum
{
    EPWM_INT_SOCABPRD_NONE       = 0, /*Never generate EPWMxSOCA or EPWMxSOCB pulses*/
    EPWM_INT_SOCABPRD_SOCABCNT01 = 1, /*When ETPS[SOCACNT]=01, EPWMxSOCA or EPWMxSOCB pulse is generated*/
    EPWM_INT_SOCABPRD_SOCABCNT10 = 2, /*When ETPS[SOCACNT]=10, EPWMxSOCA or EPWMxSOCB pulse is generated*/
    EPWM_INT_SOCABPRD_SOCABCNT11 = 3, /*When ETPS[SOCACNT]=11, EPWMxSOCA or EPWMxSOCB pulse is generated*/
}EPWM_INT_SOCABPRDx;

typedef struct
{
    EPWM_INT_SOCABCNTx SOCBCNT;
    EPWM_INT_SOCABPRDx SOCBPRD;
    EPWM_INT_SOCABCNTx SOCACNT;
    EPWM_INT_SOCABPRDx SOCAPRD;
    EPWM_INT_SOCABCNTx INTCNT;
    EPWM_INT_SOCABPRDx INTPRD;
}epwm_etps_init_t;

/*status flag*/
typedef enum
{
    EPWM_ETSTATUS_SOCB = 3,
    EPWM_ETSTATUS_SOCA = 2,
    EPWM_ETSTATUS_INT  = 0
}EPWM_ETSTATUSx;

typedef enum
{
    EPWM_SOCAB_NONE=0,
    EPWM_SOCAB_FORCE=1,
}EPWM_SOCABx;

typedef struct
{
    EPWM_SOCABx SOCB;
    EPWM_SOCABx SOCA;
}epwm_etfrc_init_t;

typedef struct
{
    unsigned short TBPRD;  
    unsigned short CMPA;
    unsigned short CMPB;
    unsigned short CPR1;
    unsigned short CPR2;
    unsigned short DBRED;
    unsigned short DBFED;
    unsigned short TBPHS; 
    /*Set in EPWMxSYNCI synchronization, the initial value of the time_gen counter controls the phase of PWM. When TBCTL[PHSEN]=0, the synchronization signal is ignored.
    When TBCTL[PHSEN]=1, when EPWMxSYNCI is valid or software forces synchronization, the counter value is equal to TBPHS*/
    epwm_tbctl_init_t TBCTL;
    
    epwm_cmpctrl_init_t CMPCTL;
    
    epwm_aqctlx_init_t AQCTLA;
    epwm_aqctlx_init_t AQCTLB;
    
    epwm_aqsfrc_init_t AQSFRC;
    epwm_aqcsfrc_init_t AQCSFRC;
    epwm_dbctl_init_t DBCTL;
    epwm_tzsel_init_t TZSEL;
    epwm_tzctl_init_t TZCTL;
    epwm_etsel_init_t ETSEL;
    epwm_etps_init_t ETPS;
    epwm_etfrc_init_t ETFRC;
}epwm_init_t;


void epwm_soc_config(EPWM_TypeDef* epwmx,EPWM_SOCx socx,EPWM_SOCABSELx socsel);
void epwm_tzeint_enable(EPWM_TypeDef* epwmx,EPWM_TZINTx tzint,FunctionalState cmd);
void epwm_tzclr_clear(EPWM_TypeDef* epwmx,EPWM_TZCLRx tzclr);
void epwm_cpr1_config(EPWM_TypeDef* epwmx,unsigned short cpr1val);
void epwm_cpr2_config(EPWM_TypeDef* EPWMx,unsigned short cpr2val);
void epwm_aqsfrc_config(EPWM_TypeDef* EPWMx,epwm_aqsfrc_init_t* aqsfrc_init);
void epwm_aqcsfrc_config(EPWM_TypeDef* EPWMx,epwm_aqcsfrc_init_t* aqcsfrc_init);
void epwm_dbctl_config(EPWM_TypeDef* EPWMx,epwm_dbctl_init_t* dbctl_init);
void epwm_dbred_config(EPWM_TypeDef* EPWMx,unsigned short dbred);
void epwm_dbfed_config(EPWM_TypeDef* EPWMx,unsigned short dbfed);
void epwm_tzsel_config(EPWM_TypeDef* EPWMx,epwm_tzsel_init_t* tzsel_init);
void epwm_tzctl_config(EPWM_TypeDef* EPWMx,epwm_tzctl_init_t* tzctl_init);
void epwm_tzfrc_enable(EPWM_TypeDef* EPWMx,EPWM_TZCLRx tz);
int epwm_get_tzflag(EPWM_TypeDef* EPWMx,EPWM_TZCLRx tz);
void epwm_etsel_config(EPWM_TypeDef* EPWMx,epwm_etsel_init_t* etsel_init);
void epwm_etsel_interrupt_enable(EPWM_TypeDef* EPWMx,FunctionalState cmd);
void epwm_etps_config(EPWM_TypeDef* EPWMx,epwm_etps_init_t* etps_init);
void epwm_etclr_clear(EPWM_TypeDef* EPWMx,EPWM_ETSTATUSx etstatus);
void epwm_etclr_clear_all(EPWM_TypeDef* EPWMx);
void epwm_etfrc_config(EPWM_TypeDef* EPWMx,epwm_etfrc_init_t* etfrc_init);
void epwm_init(EPWM_TypeDef* epwmx,epwm_init_t* EPWMInit_Struct);


void epwm_tbctl_config(EPWM_TypeDef* EPWMx,epwm_tbctl_init_t* tbctl_init);
void epwm_tbprd_config(EPWM_TypeDef* EPWMx,unsigned short tbprd);
void epwm_cmpa_config(EPWM_TypeDef* epwmx,unsigned short cmpaval);
void epwm_cmpb_config(EPWM_TypeDef* EPWMx,unsigned short cmpbval);
void epwm_aqctla_config(EPWM_TypeDef* EPWMx,epwm_aqctlx_init_t* aqctla_init);
void epwm_aqctlb_config(EPWM_TypeDef* EPWMx,epwm_aqctlx_init_t* aqctlb_init);
void epwm_cmpctrl_config(EPWM_TypeDef* EPWMx,epwm_cmpctrl_init_t* cmpctrl_init);
void epwm_start(EPWM_TypeDef* EPWMx);
void epwm_stop(EPWM_TypeDef* EPWMx);


#ifdef __cplusplus
}
#endif


#endif /*_CI13LC_EPWM_H*/
