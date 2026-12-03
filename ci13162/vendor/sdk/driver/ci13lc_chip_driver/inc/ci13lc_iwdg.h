/**
 * @file ci13lc_iwdg.h
 * @brief  Watchdog driver file
 * @version 0.1
 * @date 2019-04-03
 *
 * @copyright Copyright (c) 2019  Chipintelli Technology Co., Ltd.
 *
 */

#ifndef _CI13LC_IWDG_H_
#define _CI13LC_IWDG_H_

#include "ci13lc.h"

/**
 * @ingroup ci13lc_chip_driver
 * @defgroup ci13lc_iwdg ci13lc_iwdg
 * @brief CI13LCChip IWDG driver
 * @{
 */

#ifdef __cplusplus
extern "C" {
#endif

#define IWDG_S_COUNT  (get_src_clk() / 16)    /*count value for 1 second*/
#define IWDG_MS_COUNT (IWDG_S_COUNT / 1000)   /*Count value for timing 1ms*/

/**
 * @brief Controller definition
 */
typedef enum
{
	IWDG = HAL_IWDG_BASE,/*!< IWDG Controller */
}iwdg_base_t;

/**
 * @brief Interrupt switch definition
 */
typedef enum
{
	iwdg_irqen_enable = 1,/*!< Interrupt enable */
    iwdg_irqen_disable = 0,/*!< Interrupt disabled */
}iwdg_irqen_t;

/**
 * @brief Reset switch definition
 */
typedef enum
{
	iwdg_resen_enable = 1,/*!<reset enable */
    iwdg_resen_disable = 0,/*!<Reset inhibit */
}iwdg_resen_t;

/**
 * @brief iwdgConfiguration structure
 */
typedef struct
{
	unsigned int count;/*!< count value */
    iwdg_irqen_t irq;/*!< interrupt switch */
    iwdg_resen_t res;/*!< reset switch */
}iwdg_init_t;

/*!<Function interface declaration */
void iwdg_init(iwdg_base_t base,iwdg_init_t init);
void iwdg_open(iwdg_base_t base);
void iwdg_close(iwdg_base_t base);
void iwdg_feed(iwdg_base_t base);
void iwdg_irqhander(void);
void iwdg_config_reset(iwdg_base_t base);


#ifdef __cplusplus
}
#endif

/**
 * @}
 */

#endif