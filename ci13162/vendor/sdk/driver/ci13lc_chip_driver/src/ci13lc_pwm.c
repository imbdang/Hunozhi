/**
 * @file ci13lc_pwm.c
 * @brief  PWMdriver file
 * @version 0.1
 * @date 2019-04-03
 *
 * @copyright Copyright (c) 2019  Chipintelli Technology Co., Ltd.
 *
 */
#include "ci13lc_pwm.h"
#include "ci_assert.h"
#include "ci_log.h"


typedef struct
{
	/*configuration register*/
	volatile unsigned int pwm_cfg;		/*offect:0x00; Function: frequency division coefficient, counting mode, clock source, interrupt polarity, interrupt signal width*/
	/*Configuration register 1*/
	volatile unsigned int pwm_cfg1;		/*offect:0x04;Function: re-count, pause counting, clear interrupt, current count value position*/
	/*event register*/
	volatile unsigned int pwm_ew;		/*offect:0x08;Function: event counting*/
	/*period register*/
	volatile unsigned int pwm_sc;		/*offect:0x0c;Function: counting period value*/
	/*Count value register*/
	volatile unsigned int pwm_cc;		/*offect:0x10; function: current count value*/
	/*pwm period register*/
	volatile unsigned int pwm_spwmc;	/*offect:0x14;Function: pwm period value*/
	/*Configuration register 0*/
	volatile unsigned int pwm_cfg0;		/*offect:0x18;Function: counter clock, timer_reset_in signal enable, timer_ru signal enable*/
    /*Glitch handling register*/
    volatile unsigned int pwm_restart_md; /*off:0x1c; Function: Whether to take effect immediately after configuring RES or wait until the PWM wave being output is completed to take effect.*/
}pwm_register_t;

/**
 * @brief pwminitialization
 *
 * @param base Peripheral base address
 * @param init Initialization structure
 */
void pwm_init(pwm_base_t base,pwm_init_t init)
{
    /* Function realization */
    pwm_register_t* pwm_p = (pwm_register_t*)base;
    /*Configure pwm*/
	unsigned int temp = 0;
    temp &= ~(0x1 << 0);/*Frequency division coefficient No frequency division*/
    temp |= (0x1 << 2);/*counting mode auto*/
    if(pwm_clk_pclk == init.clk_sel)
    {
    	temp &= ~(0x1 << 5);/*Clock source (0 pclk, 1 exit)*/
    }
    else
    {
    	temp |= (0x1 << 5);/*Clock source (0 pclk, 1 exit)*/
    }
	pwm_p->pwm_cfg = temp;
    pwm_p->pwm_cfg1 |= (0x1 << 3);/*Current count value (1 current position count value, 0 count value before the current position)*/
    if(init.clk_sel == 0)
    {
    	pwm_p->pwm_sc = get_apb_clk() / (init.freq);/*counting period*/
    }
    else
    {
    	pwm_p->pwm_sc = get_src_clk() / 16 / (init.freq);/*Counting period, when selecting src clock, the default frequency is divided by 16*/
    }
	pwm_p->pwm_spwmc = pwm_p->pwm_sc * (init.duty) / (init.duty_max);/*pwm cycle*/
}

/**
 * @brief Start pwm
 *
 * @param base Peripheral base address
 */
void pwm_start(pwm_base_t base)
{
    /* Function realization */
    pwm_register_t* pwm_p = (pwm_register_t*)base;
    /*Count value reset*/
	pwm_p->pwm_cfg1 |= (0x1 << 0);/*Recount (1 recounts, 0 has no effect)*/
    /*Start normal counting*/
    pwm_p->pwm_cfg1 &= ~(0x1 << 1);/*Pause count (1 for pause count, 0 for normal count)*/
}

/**
 * @brief pausepwm
 *
 * @param base Peripheral base address
 */
void pwm_stop(pwm_base_t base)
{
    /* Function realization */
    pwm_register_t* pwm_p = (pwm_register_t*)base;
    /*Pause counting*/
	pwm_p->pwm_cfg1 |= (0x1 << 1);/*Pause count (1 for pause count, 0 for normal count)*/
}

/**
 * @brief Set pwm duty cycle
 *
 * @param base Peripheral base address
 * @param duty duty cycle
 * @param duty_max Maximum duty cycle
 */
void pwm_set_duty(pwm_base_t base,unsigned int duty,unsigned int duty_max)
{
    /* Function realization */
    pwm_register_t* pwm_p = (pwm_register_t*)base;
    pwm_p->pwm_spwmc = pwm_p->pwm_sc * duty / duty_max;

    pwm_p->pwm_cfg1 |= (0x1 << 0);/*Recount (1 recounts, 0 has no effect)*/
}

/**
 * @brief Set pwm restart_md recount effective mode
 *
 * @param base Peripheral base address
 * @param cmd 0, re-counting takes effect immediately; 1, waits for the ongoing PWM wave to be completely output before re-counting takes effect.
 */
void pwm_set_restart_md(pwm_base_t base, uint8_t cmd)
{
    /* Function realization */
    pwm_register_t* pwm_p = (pwm_register_t*)base;

    if(cmd)
    {
        pwm_p->pwm_restart_md |= (0x1 << 0); /*Recount (1: Wait until the PWM wave being output is completed before it takes effect)*/
    }
    else
    {
        pwm_p->pwm_restart_md &= ~(0x1 << 0); /*Recount (0: effective immediately)*/
    }
}

/**
 * @brief Set the level after pwm stops
 *
 * @param base Peripheral base address
 * @param level Level selection
 */
void pwm_set_stop_level(pwm_base_t base, pwm_level_t level)
{
    /* Function realization */
    pwm_register_t* pwm_p = (pwm_register_t*)base;

    if(PWM_LEVEL_HIGH == level)
    {
        pwm_p->pwm_restart_md |= (0x1 << 1); 
    }
    else
    {
        pwm_p->pwm_restart_md &= ~(0x1 << 1); 
    }
}