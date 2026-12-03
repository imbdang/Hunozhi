/**
 * @file ci13lc_pvdc.c
 * @brief  Watchdog driver file
 * @version 0.1
 * @date 2024-04-019
 *
 * @copyright Copyright (c) 2024  Chipintelli Technology Co., Ltd.
 *
 */
#include "ci_pvdc.h"

/**
 * @brief Register unlock
 * 
 */
void pvdc_reg_unlock()
{
    PVDC->PVDC_LOCK = 0x5a5a5a5a;
}

/**
 * @brief Register lock
 * 
 */
void pvdc_reg_lock()
{
    PVDC->PVDC_LOCK = 0;
}

/**
 * @brief Read pvdc raw interrupt status
 * 
 * @param intr , interrupt selection
 */
uint8_t pvdc_raw_irq_status(pvdc_intr_t intr)
{
    return (PVDC->PVDC_INTR_RAW & (0x1 << intr));
}

/**
 * @brief Read masked interrupt status
 * 
 * @param intr , interrupt selection
 */
uint8_t pvdc_mask_irq_status(pvdc_intr_t intr)
{
    return (PVDC->PVDC_INTR & (0x1 << intr)) >> intr;
}

/**
 * @brief clear interrupt status
 * 
 * @param intr , interrupt selection
 */
void pvdc_clear_irq(pvdc_intr_t intr)
{
    //PVDC->PVDC_INTR |= (0x1 << intr);
    PVDC->PVDC_INTR_RAW |= (0x1 << intr);
}

/**
 * @brief Configure interrupt masking
 * 
 * @param en: ENABLE, shielded; DISABLE, not shielded
 */
void pvdc_irq_mask(pvdc_intr_t intr,FunctionalState en)
{
    PVDC->PVDC_INTR_MASK &= ~(0x1 << intr);
    PVDC->PVDC_INTR_MASK |= (en << intr);
}

/**
 * @brief Read the first interrupt voltage comparison result
 * 
 * @return 0 ~ 1
 */
pvdc_result_t pvdc_get_irq_pvd_result()
{
    return (PVDC->PVDC_VOL & (0x1 << 3)) >> 3;
}

/**
 * @brief Read the first interrupt voltage value
 * 
 * @return 0 ~ 7（2.4V ~ 3.1V，step is 100mV）
 */
pvdc_vol_t pvdc_get_irq_vol()
{
    return (PVDC->PVDC_VOL & (0x7 << 0));
}

/**
 * @brief pvdcenable
 * 
 * @param en: ENABLE, open; DISABLE, close
 */
void pvdc_enable(FunctionalState en)
{
    PVDC->PVDC_EN &= ~(0x1 << 0);
    PVDC->PVDC_EN |= (en << 0);
}

/**
 * @brief Set high threshold voltage
 * 
 * @param threshold：0 ~ 7（2.4V ~ 3.1V，step is 100mV）
 */
void pvdc_set_vol_high_threshold(pvdc_vol_t threshold)
{
    PVDC->PVDC_TH &= ~(0x7 << 4);
    PVDC->PVDC_TH |= (threshold << 4);
}

/**
 * @brief Set low threshold voltage
 * 
 * @param threshold：0 ~ 7（2.4V ~ 3.1V，step is 100mV）
 */
void pvdc_set_vol_low_threshold(pvdc_vol_t threshold)
{
    PVDC->PVDC_TH &= ~(0x7 << 0);
    PVDC->PVDC_TH |= (threshold << 0);
}

/**
 * @brief Read scan real-time voltage comparison results
 * 
 * @return 0 ~ 1
 */
pvdc_result_t pvdc_get_current_pvd_result()
{
    return (PVDC->PVDC_CFG_VOL & (0x1 << 3)) >> 3;
}

/**
 * @brief Read scanning real-time voltage value
 * 
 * @return 0 ~ 7（2.4V ~ 3.1V，step is 100mV）
 */
pvdc_vol_t pvdc_get_current_vol()
{
    return (PVDC->PVDC_CFG_VOL & (0x7 << 0));
}

/**
 * @brief Configure scan interval
 *        Taking 8K as the time unit, scan interval = 125 us * (time + 1)
 * 
 * @param time：0 ~ 4095
 */
void pvdc_scan_interval_time(uint16_t time)
{
    PVDC->PVDC_TIME &= ~(0xFFF << 0);
    PVDC->PVDC_TIME |= (time << 0);
}

/**
 * @brief When the analog voltage value keeps jumping between Vth and Vtl, the maximum number of waits
 * 
 * @param times：0 ~ 15
 */
void pvdc_max_wait_times(uint16_t times)
{
    PVDC->PVDC_MAX_VAL &= ~(0xF << 0);
    PVDC->PVDC_MAX_VAL |= (times << 0);
}

void PVDC_IRQHandler()
{
    if(pvdc_mask_irq_status(PVDC_INTR_BELOW_LOW))
    {
        pvdc_clear_irq(PVDC_INTR_BELOW_LOW);
    }
    if(pvdc_mask_irq_status(PVDC_INTR_BETWEEN_LOW_HIGH))
    {
        pvdc_clear_irq(PVDC_INTR_BETWEEN_LOW_HIGH);
    }
    if(pvdc_mask_irq_status(PVDC_INTR_ABOVE_HIGH))
    {
        pvdc_clear_irq(PVDC_INTR_ABOVE_HIGH);
    }
}
/***************** (C) COPYRIGHT Chipintelli Technology Co., Ltd. *****END OF FILE****/