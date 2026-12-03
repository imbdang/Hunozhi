/**
 * @file ci13lc_pwm.h
 * @brief  PWMdriver file
 * @version 0.1
 * @date 2019-04-03
 *
 * @copyright Copyright (c) 2019  Chipintelli Technology Co., Ltd.
 *
 */

#ifndef _CI13LC_PWM_H_
#define _CI13LC_PWM_H_

#include "ci_system.h"

/**
 * @ingroup ci13lc_chip_driver
 * @defgroup ci13lc_pwm ci13lc_pwm
 * @brief CI13LCChip PWM driver
 * @{
 */

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Controller definition
 */
typedef enum
{
    PWM0 = HAL_PWM0_BASE,/*!< PWM0 controller */
    PWM1 = HAL_PWM1_BASE,/*!< PWM1 controller */
    PWM2 = HAL_PWM2_BASE,/*!< PWM2 controller */
    PWM3 = HAL_PWM3_BASE,/*!< PWM3 controller */
}pwm_base_t;

/**
 * @brief stoplevel selection after
 */
typedef enum
{   
    PWM_LEVEL_LOW = 0,
    PWM_LEVEL_HIGH = 1,
}pwm_level_t;

/**
 * @brief Clock selection
 */
typedef enum
{
	pwm_clk_pclk = 0,/*!< pclk  */
	pwm_clk_exit = 1,/*!< src  */
}pwm_clk_sel_t;

/**
 * @brief PWMConfiguration structure
 */
typedef struct
{
	pwm_clk_sel_t clk_sel;           /*!<Clock source selection, 0: PCLK, 1: SRC clock */
    unsigned int freq;              /*!< pwm frequency unit: HZ */
    unsigned int duty;              /*!< pwm duty cycle */
    unsigned int duty_max;          /*!< pwm maximum duty cycle */
}pwm_init_t;

void pwm_init(pwm_base_t base,pwm_init_t init);
void pwm_start(pwm_base_t base);
void pwm_stop(pwm_base_t base);
void pwm_set_duty(pwm_base_t base,unsigned int duty,unsigned int duty_max);
void pwm_set_restart_md(pwm_base_t base, uint8_t cmd);
void pwm_set_stop_level(pwm_base_t base, pwm_level_t level);

#ifdef __cplusplus
}
#endif

/**
 * @}
 */

#endif
