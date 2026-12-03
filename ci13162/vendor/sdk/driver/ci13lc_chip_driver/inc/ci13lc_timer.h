/**
 * @file ci13lc_timer.h
 * @brief  Timerdriver file
 * @version 0.1
 * @date 2019-04-03
 *
 * @copyright Copyright (c) 2019  Chipintelli Technology Co., Ltd.
 *
 */

#ifndef _CI13LC_TIMER_H_
#define _CI13LC_TIMER_H_

#include "ci_system.h"

/**
 * @ingroup ci13lc_chip_driver
 * @defgroup ci13lc_timer 
 * @brief CI13LCChipTIMER driver
 * @{
 */

#ifdef __cplusplus
extern "C" {
#endif

#define TIMER_S_COUNT  (get_apb_clk())         /*count value for 1 second*/
#define TIMER_MS_COUNT (get_apb_clk() / 1000)  /*Count value for timing 1ms*/

/**
 * @brief TIMERController definition
 */
typedef enum
{
	TIMER0     = HAL_TIMER0_BASE,/*!< TIMER0 controller */
	TIMER1     = HAL_TIMER1_BASE,/*!< TIMER1Controller */
}timer_base_t;

/**
 * @brief Counting mode definition
 */
typedef enum
{
	timer_count_mode_single = 0,/*!< Single cycle mode */
	timer_count_mode_auto = 1,	/*!< Auto-recount mode */
	timer_count_mode_free = 2,	/*!< Free counting mode */
	timer_count_mode_event = 3,	/*!<Event counting mode */
}timer_count_mode_t;

/**
 * @brief Frequency division coefficient definition
 */
typedef enum
{
	timer_clk_div_0 = 0,	/*!< No frequency division */
	timer_clk_div_2 = 1,	/*!< 2 frequency divider */
	timer_clk_div_4 = 2,	/*!< 4 division frequency */
	timer_clk_div_16 = 3,	/*!<16 frequency division */
}timer_clock_div_t;

/**
 * @brief Interrupt signal width definition
 */
typedef enum
{
	timer_iqr_width_f = 0,/*!< Cleared by TIMER_CFG1[CT] */
	timer_iqr_width_2 = 1,/*!< 2 clock cycles */
	timer_iqr_width_4 = 2,/*!< 4 clock cycles */
	timer_iqr_width_8 = 3,/*!< 8 clock cycles */
}timer_iqr_width_t;

/**
 * @brief Clock selection
 */
typedef enum
{
	timer_clk_pclk = 0,/*!< pclk  */
	timer_clk_exit = 1,/*!< exit  */
}timer_clk_sel_t;

/**
 * @brief timerConfiguration structure definition
 */
typedef struct
{
	timer_count_mode_t mode;/*!< Counting mode */
	timer_clock_div_t div;/*!< clock division factor */
	timer_iqr_width_t width;/*!<Interrupt signal width */
	unsigned int count;/*!< count value */
	timer_clk_sel_t clk_sel;
}timer_init_t;

//Function interface declaration
void timer_init(timer_base_t base,timer_init_t init);
void timer_set_mode(timer_base_t base,timer_count_mode_t mode);
void timer_start(timer_base_t base);
void timer_stop(timer_base_t base);
void timer_event_start(timer_base_t base);
void timer_set_count(timer_base_t base,unsigned int count);
void timer_get_count(timer_base_t base,unsigned int* count);
void timer_cascade_set(timer_base_t base,unsigned int count);
void timer_clear_irq(timer_base_t base);

#ifdef __cplusplus
}
#endif

/**
 * @}
 */

#endif
