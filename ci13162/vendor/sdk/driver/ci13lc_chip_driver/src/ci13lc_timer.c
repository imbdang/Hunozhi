/**
 * @file ci13lc_timer.c
 * @brief  Timerdriver file
 * @version 0.1
 * @date 2019-04-03
 *
 * @copyright Copyright (c) 2019  Chipintelli Technology Co., Ltd.
 *
 */
#include "ci_core_eclic.h"
#include "ci_timer.h"
#include "ci_assert.h"
#include "ci_log.h"

typedef struct
{
	/*configuration register*/
	volatile unsigned int timer_cfg;	/*offect:0x00; Function: frequency division coefficient, counting mode, clock source, interrupt polarity, interrupt signal width*/
	/*Configuration register 1*/
	volatile unsigned int timer_cfg1;	/*offect:0x04;Function: re-count, pause counting, clear interrupt, current count value position*/
	/*event register*/
	volatile unsigned int timer_ew;		/*offect:0x08;Function: event counting*/
	/*period register*/
	volatile unsigned int timer_sc;		/*offect:0x0c;Function: counting period value*/
	/*Count value register*/
	volatile unsigned int timer_cc;		/*offect:0x10; function: current count value*/
	/*pwm period register*/
	volatile unsigned int timer_spwmc;	/*offect:0x14;Function: pwm period value*/
	/*Configuration register 0*/
	volatile unsigned int timer_cfg0;	/*offect:0x18;Function: counter clock, timer_reset_in signal enable, timer_ru signal enable*/
}timer_register_t;

/**
 * @brief Timer initialization
 *
 * @param base Peripheral base address
 * @param init Initialization structure
 */
void timer_init(timer_base_t base,timer_init_t init)
{
    /* Function realization */
    timer_register_t* timer_p = (timer_register_t*)base;
    if(init.width != timer_iqr_width_f)
    {
        switch(base)
        {
            case TIMER0:
            {
                eclic_set_posedge_trig(TIMER0_IRQn);
                break;
            }
            case TIMER1:
            {
                eclic_set_posedge_trig(TIMER1_IRQn);
                break;
            }
        }
    }
    else
    {
        switch(base)
        {
            case TIMER0:
            {
            	eclic_set_level_trig(TIMER0_IRQn);
                break;
            }
            case TIMER1:
            {
            	eclic_set_level_trig(TIMER1_IRQn);
                break;
            }
        }
    }
    /*Configure timer*/
	unsigned int temp = 0;
    temp |= init.div;
    temp |= (init.mode << 2);
    temp &= ~(0x1 << 5);/*Clock source (0 pclk, 1 src clock)*/
    temp &= ~(0x1 << 6);/*Interrupt polarity (0 is high and effective, 1 is low and effective)*/
    temp &= ~(0x3 << 7);
    temp |= (init.width << 7);/*Interrupt signal width*/
	timer_p->timer_cfg = temp;
	temp = 0;
    temp |= (0x1 << 2);/*Clear interrupt (1 clears interrupt, 0 has no effect)*/
    temp |= (0x1 << 3);/*Current count value (1 current position count value, 0 count value before the current position)*/
	timer_p->timer_cfg1 = temp;
    timer_p->timer_ew = 0x1;/*Event count (0 has no effect, 1 reduces the counter by one)*/
    timer_p->timer_sc = init.count;/*counting period value*/
}

/**
 * @brief Set counting mode
 *
 * @param base TIMER0/TIMER1
 * @param mode timer_mode_single/timer_mode_auto/timer_mode_free/timer_mode_event
 */
void timer_set_mode(timer_base_t base,timer_count_mode_t mode)
{
    /* Function realization */
    timer_register_t* timer_p = (timer_register_t*)base;
    /*Select timer mode*/
    timer_p->timer_cfg &= ~(7 << 2);
    timer_p->timer_cfg |= (mode << 2);
}

/**
 * @brief Start timer
 *
 * @param base TIMER0/TIMER1
 */
void timer_start(timer_base_t base)
{
    /* Function realization */
    timer_register_t* timer_p = (timer_register_t*)base;
    /*Count value reset*/
	timer_p->timer_cfg1 |= (0x1 << 0);/*Recount control (1 recounts, 0 has no effect)*/
    /*Start normal counting*/
    timer_p->timer_cfg1 &= ~(0x1 << 1);/*Pause counting control (1 pause counting, 0 normal counting)*/
    /*clear interrupt*/
    timer_p->timer_cfg1 |= 1 << 2;
}

/**
 * @brief Pause timer
 *
 * @param base TIMER0/TIMER1
 */
void timer_stop(timer_base_t base)
{
    /* Function realization */
    timer_register_t* timer_p = (timer_register_t*)base;
    timer_p->timer_cfg1 |= (0x1 << 1);/*Pause count (1 for pause count, 0 for normal count)*/
    /*clear interrupt*/
    timer_p->timer_cfg1 |= 1 << 2;
}

/**
 * @brief Event counting (must be in event counting mode)
 *
 * @param base TIMER0/TIMER1
 */
void timer_event_start(timer_base_t base)
{
    /* Function realization */
    timer_register_t* timer_p = (timer_register_t*)base;
    timer_p->timer_ew = 0x1;/*Event count (0 has no effect, 1 reduces the counter by one), and sets the event flag.*/
}

/**
 * @brief Set timing period
 *
 * @param base TIMER0/TIMER1
 * @param count counting period
 */
void timer_set_count(timer_base_t base,unsigned int count)
{
    /* Function realization */
    timer_register_t* timer_p = (timer_register_t*)base;
	timer_p->timer_sc = count;/*Set counting period*/
}

/**
 * @brief Get the current count value
 *
 * @param base TIMER0/TIMER1
 * @param count Current count value
 */
void timer_get_count(timer_base_t base,unsigned int* count)
{
    /* Function realization */
    timer_register_t* timer_p = (timer_register_t*)base;
	*count = timer_p->timer_cc;/*Get the current count value*/
}

/**
 * @brief Set cascade clock counting mode
 *
 * @param base TIMER0/TIMER1
 * @param count count value
 */
void timer_cascade_set(timer_base_t base,unsigned int count)
{
    /* Function realization */
    timer_register_t* timer_p = (timer_register_t*)base;
	timer_p->timer_cfg0 |= (0x1 << 0);/*Get the current count value*/
    timer_p->timer_sc = count;/*Set counting period*/
}


/**
 * @brief clear interrupt
 *
 * @param base TIMER0/TIMER1
 */
void timer_clear_irq(timer_base_t base)
{
    timer_register_t* timer_p = (timer_register_t*)base;
	/*clear interrupt*/
    timer_p->timer_cfg1 |= 1 << 2;
}
