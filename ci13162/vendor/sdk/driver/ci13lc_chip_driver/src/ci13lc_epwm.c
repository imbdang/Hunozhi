/**
 * @file ci13lc_epwm.c
 * @brief  PWMdriver file
 * @version 0.1
 * @date 2023-07-11
 *
 * @copyright Copyright (c) 2023  Chipintelli Technology Co., Ltd.
 *
 */

#include "ci13lc_epwm.h"

/**
  * @Function: trigger time selection of EPWMx trigger signal
  * @Note: None  
  * @Parameter: 1.EPWMx: EPWM group
  *           2.socx: EPWM triggered PWM wave selection, EPWM_SOCA, EPWM_SOCB
  *        3.socsel: Trigger moment selection
  * @return value: none
  */
void epwm_soc_config(EPWM_TypeDef* EPWMx,EPWM_SOCx socx,EPWM_SOCABSELx socsel)
{
    EPWMx->ETSEL &= ~(0xF<<(6+5*socx));
    EPWMx->ETSEL |= (socsel<<(6+5*socx));
}

/**
  * @Note: None  
  * @Function: EPWM brake interrupt enable control
  * @Parameter: 1.EPWMx:EPWM group
  *        2. EPWMtzint, brake interrupt type selection 
  *        3. cmd, ENABLE enables interrupts; DISABLE disables interrupts
  * @return: none
  */
void epwm_tzeint_enable(EPWM_TypeDef* EPWMx,EPWM_TZINTx tzint,FunctionalState cmd)
{
    if(cmd!=ENABLE)
    {
        EPWMx->TZEINT &=~(1<<tzint);
    }
    else
    {
        EPWMx->TZEINT |=(1<<tzint);
    }
}

/**
  * @Function: EPWM brake interrupt status clear
  * @Note: None  
  * @Parameter: 1.EPWMx:EPWM group
  *        2.tzclr interrupt status selection
  * @return value: none
  */
void epwm_tzclr_clear(EPWM_TypeDef* EPWMx,EPWM_TZCLRx tzclr)
{
    EPWMx->TZCLR |=(1<<tzclr);
}

/**
  * @Function: EPWM control register configuration
  * @Note: None  
  *@Parameter: 1.EPWMx:EPWM group
  *       2.tbctl_init initializes the structure pointer
  * @return value: none
  */
void epwm_tbctl_config(EPWM_TypeDef* EPWMx,epwm_tbctl_init_t* tbctl_init)
{
      EPWMx->TBCTL = (tbctl_init->FREESOFT<<14)|\
      (tbctl_init->PHSDIR<<13)|\
      (tbctl_init->CLKDIV <<10)|\
      (tbctl_init->CNTEN<<9)|\
      (tbctl_init->SWFSNC<<6)|\
      (tbctl_init->SYNCOSEL <<4)|\
      (tbctl_init->PRDLD<<3)|\
      (tbctl_init->PHSEN<<2)|\
      (tbctl_init->CTRMODE<<0);        
}

/**
  * @Function: EPWM counting period value configuration
  * @Note: None  
  * @Parameter: 1.EPWMx: EPWM group, EPWM1, EPWM2, EPWM3, EPWM(
  *         EPWM is mapped to EPWM1, EPWM2, EPWM3 at the same time)
  *        2.tbprd counting period value 16 bits
  * @return value: none
  */
void epwm_tbprd_config(EPWM_TypeDef* EPWMx,unsigned short tbprd)
{
    EPWMx->TBPRD = tbprd & 0xffff;
}

/**
  * @Function: EPWM comparison control register configuration
  * @Note: None  
  * @Parameter: 1.EPWMx:EPWM group
  *        2.cmpctrl_init initializes the structure pointer
  * @return value: none
  */
void epwm_cmpctrl_config(EPWM_TypeDef* EPWMx,epwm_cmpctrl_init_t* cmpctrl_init)
{
    EPWMx->CMPCTL = (cmpctrl_init->SHDWBMODE>>6)|\
      (cmpctrl_init->SHDWAMODE>>4)|\
      (cmpctrl_init->LOADBMODE>>2)|\
      (cmpctrl_init->LOADAMODE>>0);
}

/**
  * @Function: Value configuration of EPWM comparison register CMPA
  * @Note: None  
  * @Parameter: 1.EPWMx:EPWM group
  *        2.cmpaval comparison value, 16 bits
  *@return value: none
  */
void epwm_cmpa_config(EPWM_TypeDef* EPWMx,unsigned short cmpaval)
{
    EPWMx->CMPA = cmpaval & 0xffff;
}

/**
  * @Function: Value configuration of EPWM comparison register CMPB
  * @Note: None  
  * @Parameter: 1.EPWMx:EPWM group
  *        2.cmpbval comparison value, 16 bits
  * @return value: none
  */
void epwm_cmpb_config(EPWM_TypeDef* EPWMx,unsigned short cmpbval)
{
    EPWMx->CMPB = cmpbval & 0xffff ;
}

/**
  * @Function: Value configuration of EPWM’s cpr1 register
  * @Note: None  
  * @Parameter: 1.EPWMx:EPWM group
  *        2.cpr1val comparison value, 16 bits
  * @return value: none
  */
void epwm_cpr1_config(EPWM_TypeDef* EPWMx,unsigned short cpr1val)
{
    EPWMx->CPR1 = cpr1val & 0xffff;
}

/**
  * @Function: Value configuration of EPWM’s cpr2 register
  * @Note: None  
  * @Parameter: 1.EPWMx: EPWM group, EPWM1, EPWM2, EPWM3, EPWM(
  *         EPWM is mapped to EPWM1, EPWM2, EPWM3 at the same time)
  *        2.cpr2val comparison value, 16 bits
  * @return value: none
  */
void epwm_cpr2_config(EPWM_TypeDef* EPWMx,unsigned short cpr2val)
{
    EPWMx->CPR2 = cpr2val & 0xffff;
}

/**
  * @Function: AQCTLA register configuration of EPWM
  * @Note: None  
  * @Parameter: 1.EPWMx:EPWM group
  *        2.aqctla_init initializes the structure pointer
  * @return value: none
  */
void epwm_aqctla_config(EPWM_TypeDef* EPWMx,epwm_aqctlx_init_t* aqctla_init)
{
    EPWMx->AQCTLA = (aqctla_init->CBD<<10)|\
      (aqctla_init->CBU <<8)|\
      (aqctla_init->CAD <<6)|\
      (aqctla_init->CAU <<4)|\
      (aqctla_init->PRD <<2)|\
      (aqctla_init->ZRO <<0);
}

/**
  * @Function: EPWM’s AQCTLB register configuration
  * @Note: None  
  * @Parameter: 1.EPWMx:EPWM group
  *        2.aqctlb_init initializes the structure pointer
  * @return value: none
  */
void epwm_aqctlb_config(EPWM_TypeDef* EPWMx,epwm_aqctlx_init_t* aqctlb_init)
{
    EPWMx->AQCTLB = (aqctlb_init->CBD<<10)|\
      (aqctlb_init->CBU <<8)|\
      (aqctlb_init->CAD <<6)|\
      (aqctlb_init->CAU <<4)|\
      (aqctlb_init->PRD <<2)|\
      (aqctlb_init->ZRO <<0);
}

/**
  * @Function: EPWM’s AQSFRC register configuration (software forced control takes effect once)
  * @Note: None  
  *@Parameter: 1.EPWMx:EPWM group
  *       2.aqsfrc_init initializes the structure pointer
  *@return value: none
  */
void epwm_aqsfrc_config(EPWM_TypeDef* EPWMx,epwm_aqsfrc_init_t* aqsfrc_init)
{
    EPWMx->AQSFRC =(aqsfrc_init->RLDCSF<<6)|\
      (aqsfrc_init->OTSFB <<5)|\
      (aqsfrc_init->ACTSFB<<3)|\
      (aqsfrc_init->OTSFA <<2)|\
      (aqsfrc_init->ACTSFA<<0);
}

/**
  * @Function: EPWM’s AQCSFRC register configuration (software forced control continues to take effect)
  * @Note: None  
  * @Parameter: 1.EPWMx:EPWM group
  *        2.aqcsfrc_init initializes the structure pointer
  * @return value: none
  */
void epwm_aqcsfrc_config(EPWM_TypeDef* EPWMx,epwm_aqcsfrc_init_t* aqcsfrc_init)
{
    EPWMx->AQCSFRC =(aqcsfrc_init->CSFB<<2)|\
      (aqcsfrc_init->CSFA <<0);
}

/**
  * @Function: DBCTL register configuration of EPWM
  * @Note: None  
  * @Parameter: 1.EPWMx:EPWM group
  *        2.dbctl_init initializes the structure pointer
  * @return value: none
  */
void epwm_dbctl_config(EPWM_TypeDef* EPWMx,epwm_dbctl_init_t* dbctl_init)
{
    EPWMx->DBCTL =(dbctl_init->IN_MODE <<4)|\
      (dbctl_init->POLSEL << 2)|\
      (dbctl_init->OUT_MODE <<0);
}

/**
  * @Function: EPWM rising edge dead zone count value configuration
  * @Note: None  
  * @Parameter: 1.EPWMx:EPWM group
  *        2.dbred dead zone count value 16 bits
  * @return value: none
  */
void epwm_dbred_config(EPWM_TypeDef* EPWMx,unsigned short dbred)
{
    EPWMx->DBRED = dbred & 0XFFFF;
}

/**
  * @Function: EPWM lower edge dead zone count value configuration
  * @Note: None  
  * @Parameter: 1.EPWMx:EPWM group
  *        2.dbred dead zone count value 16 bits
  * @return value: none
  */
void epwm_dbfed_config(EPWM_TypeDef* EPWMx,unsigned short dbfed)
{
    EPWMx->DBFED = dbfed & 0XFFFF;
}

/**
  * @Function: EPWM brake selection register configuration
  * @Note: None  
  * @Parameter: 1.EPWMx:EPWM group
  *        2.tzsel_init initializes the structure pointer
  * @return value: none
  */
void epwm_tzsel_config(EPWM_TypeDef* EPWMx,epwm_tzsel_init_t* tzsel_init)
{
    char i=0;
    EPWMx->TZSEL  &= ~0xFFFF;
    for(i=1;i<7;i++)
    {
        EPWMx->TZSEL |= (tzsel_init->TZx_CBC[i] << (i-1));
        EPWMx->TZSEL |= (tzsel_init->TZx_OSHT[i] << (i+7));
    }
    EPWMx->TZSEL |= (tzsel_init->CBCMOD << 6)|\
      (tzsel_init->OSHTMOD << 14);
}

/**
  * @Function: EPWM brake control register configuration
  * @Note: None  
  * @Parameter: 1.EPWMx:EPWM group
  *        2.tzctl_init initializes the structure pointer
  * @return value: none
  */
void epwm_tzctl_config(EPWM_TypeDef* EPWMx,epwm_tzctl_init_t* tzctl_init)
{
    // char i=0;
    EPWMx->TZCTL =0x0;
    // for(i=1;i<7;i++)
    // {
    //     if(i!=4) 
    //     {
    //         EPWMx->TZCTL |=(tzctl_init->TZn_SEL[i]<<(i+3));
    //     }
    //     EPWMx->TZCTL |=(tzctl_init->TZn_EN[i]<<(i+9));
    // }
    EPWMx->TZCTL |= (tzctl_init->TZB << 2)|\
      (tzctl_init->TZA << 0);
}

/**
  * @Function: EPWM software trigger register configuration
  * @Note: None  
  * @Parameter: 1.EPWMx:EPWM group
  *        2.tz brake interrupt type
  * @return value: none
  */
void epwm_tzfrc_enable(EPWM_TypeDef* EPWMx,EPWM_TZCLRx tz)
{
    EPWMx->TZFRC |=(1<<tz);
}

/**
  * @Function: EPWM event selection register configuration
  * @Note: None  
  * @Parameter: 1.EPWMx:EPWM group
  *        2.tz brake interrupt type
  * @return value: none
  */
int epwm_get_tzflag(EPWM_TypeDef* EPWMx,EPWM_TZCLRx tz)
{
    return   EPWMx->TZFLG & (1<<tz);
}

/**
  * @Function: EPWM event selection register configuration
  * @Note: None  
  * @Parameter: 1.EPWMx:EPWM group
  *        2.etsel_init initializes the structure pointer
  * @return value: none
  */
void epwm_etsel_config(EPWM_TypeDef* EPWMx,epwm_etsel_init_t* etsel_init)
{
    EPWMx->ETSEL =(etsel_init->SOCBEN << 15)|\
      (etsel_init->SOCBSEL <<11)|\
      (etsel_init->SOCAEN << 10)|\
      (etsel_init->SOCASEL << 6)|\
      (etsel_init->INTEN << 3  )|\
      (etsel_init->INTSEL << 0);
}

/**
  * @Function: EPWM interrupt register configuration
  * @Note: None  
  * @Parameter: 1.EPWMx:EPWM group
  *        2.cmd ENABLE enables, DISABLE closes
  * @return value: none
  */
void epwm_etsel_interrupt_enable(EPWM_TypeDef* EPWMx,FunctionalState cmd)
{
    if(cmd==ENABLE)
    {
        EPWMx->ETSEL |=(1<<3);
    }
    else
    {
        EPWMx->ETSEL &=~(1<<3);
    }
}

/**
  * @Function: EPWM event prescaler register configuration
  * @Note: None  
  * @Parameter: 1.EPWMx:EPWM group
  *        2.etps_init initializes the structure pointer
  * @return value: none
  */
void epwm_etps_config(EPWM_TypeDef* EPWMx,epwm_etps_init_t* etps_init)
{
    EPWMx->ETPS = (etps_init->SOCBCNT<<14)|\
      (etps_init->SOCBPRD << 12)|\
      (etps_init->SOCACNT << 10)|\
      (etps_init->SOCAPRD <<  8)|\
      (etps_init->INTCNT  <<  2)|\
      (etps_init->INTPRD  <<  0);
}

/**
  * @Function: EPWM event interrupt clear register
  * @Note: None  
  * @Parameter: 1.EPWMx:EPWM group
  *        2.etstatus event selection
  * @return value: none
  */
void epwm_etclr_clear(EPWM_TypeDef* EPWMx,EPWM_ETSTATUSx etstatus)
{
    EPWMx->ETCLR |= (1<<(etstatus &0x3));
}

/**
  * @Function: Clear all EPWM interrupts
  * @Note: None  
  * @Parameter: 1.EPWMx:EPWM group
  * @return value: none   
  */
void epwm_etclr_clear_all(EPWM_TypeDef* EPWMx)
{
    EPWMx->ETCLR =0xF;
}

/**
  * @Function: EPWM event trigger register configuration
  * @Note: None  
  * @Parameter: 1.EPWMx:EPWM group
  *        2.etfrc_init initialization structure
  * @return value: none
  */
void epwm_etfrc_config(EPWM_TypeDef* EPWMx,epwm_etfrc_init_t* etfrc_init)
{
    EPWMx->ETFRC = (etfrc_init->SOCA << 2)|\
      (etfrc_init->SOCB << 3);
}

/**
  * @Function: EPWM counting start
  * @Note: None  
  * @Parameter: 1.EPWMx:EPWM group
  * 
  * @return value: none
  */
void epwm_start(EPWM_TypeDef* EPWMx)
{
    EPWMx->TBCTL |= (1<<9);
}

/**
  * @Function: EPWM counting stops
  * @Note: None  
  * @Parameter: 1.EPWMx:EPWM group
  * 
  * @return value: none
  */
void epwm_stop(EPWM_TypeDef* EPWMx)
{
    EPWMx->TBCTL &= ~(1<<9);
}

/**
  * @Function: EPWM initialization configuration
  * @Note: None  
  * @Parameter: 1.EPWMx:EPWM group
  *       2.init initializes the structure pointer
  * @return value: none
  */
void epwm_init(EPWM_TypeDef* EPWMx,epwm_init_t* init)
{
    epwm_tbctl_config(EPWMx,&(init->TBCTL));
    epwm_tbprd_config(EPWMx,init->TBPRD);
    epwm_cmpctrl_config(EPWMx,&(init->CMPCTL));
    epwm_cmpa_config(EPWMx,init->CMPA);
    epwm_cmpb_config(EPWMx,init->CMPB);
    epwm_cpr1_config(EPWMx,init->CPR1);
    epwm_cpr2_config(EPWMx,init->CPR2);
    epwm_aqctla_config(EPWMx,&(init->AQCTLA));
    epwm_aqctlb_config(EPWMx,&(init->AQCTLB));
    epwm_aqsfrc_config(EPWMx,&(init->AQSFRC));
    epwm_aqcsfrc_config(EPWMx,&(init->AQCSFRC));
    epwm_dbctl_config(EPWMx,&(init->DBCTL));
    epwm_dbred_config(EPWMx,init->DBRED);
    epwm_dbfed_config(EPWMx,init->DBFED);
    epwm_tzctl_config(EPWMx,&(init->TZCTL));
    epwm_tzsel_config(EPWMx,&(init->TZSEL));
    epwm_etsel_config(EPWMx,&(init->ETSEL));
    epwm_etps_config(EPWMx,&(init->ETPS));
    epwm_etclr_clear(EPWMx,EPWM_ETSTATUS_INT);
    epwm_etclr_clear(EPWMx,EPWM_ETSTATUS_SOCA);
    epwm_etclr_clear(EPWMx,EPWM_ETSTATUS_SOCB);
    epwm_etfrc_config(EPWMx,&(init->ETFRC));
}

/**
  * @Function: How many times the duty cycle decreases or increases year-on-year
  * @Parameter: 1.EPWMx:EPWM group
  *       2.bright One of the outputs has a basic duty cycle
  *       3.rate is the relative duty cycle ratio of the other channel
  * @return value: none
  */
void epwm_set_duty_decrease(EPWM_TypeDef* EPWMx, uint32_t bright, float rate)
{
    uint32_t tbprd = EPWMx->TBPRD;

    uint32_t cmpa = EPWMx->CMPA; 
    uint32_t cmpb = EPWMx->CMPB;
    if(rate < 1.0f)
    {
        cmpa = tbprd - bright;
        cmpb = (uint32_t)(bright * rate);
    }
    else
    {
        cmpa = tbprd - (uint32_t)(bright / rate);
        cmpb = bright;
    }

    //Set phase (phase/period = duty cycle)
    //cmpa configuration
    epwm_cmpa_config(EPWMx,cmpa);
    //cmpb configuration
    epwm_cmpb_config(EPWMx,cmpb);
}

/***************** (C) COPYRIGHT Chipintelli Technology Co., Ltd. *****END OF FILE****/