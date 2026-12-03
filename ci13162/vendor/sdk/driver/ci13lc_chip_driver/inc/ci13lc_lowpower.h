/**
 * @file ci13lc_lowpower.h
 * @brief Power management driver
 * @version 0.9
 * @date 2019-02-23
 * 
 * @copyright Copyright (c) 2019 Chipintelli Technology Co., Ltd.
 * 
 */
#ifndef _CI13LC_LOWPOWER_H_
#define _CI13LC_LOWPOWER_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C"{
#endif

/* Configure the required mode */
#define POWER_MODE_DOWN_FREQUENCY_EN          1
#define POWER_MODE_OSC_FREQUENCY_EN           1
#define POWER_MODE_SLEEP_EN                   0 //sleep mode is not used temporarily
#define POWER_MODE_DEEP_SLEEP_EN              0 //deep sleep mode is not used temporarily

/**
 * @ingroup ci13lc_chip_driver
 * @defgroup ci13lc_lowpower ci13lc_lowpower
 * @brief CI13LCChip power management driver
 * @{
 */

typedef enum
{
    POWER_MODE_ERR = -1,          /*!< ERR                     */
    POWER_MODE_NORMAL = 0,        /*!< normal mode                */
    POWER_MODE_DOWN_FREQUENCY = 1,/*!< Downclocking mode                */
    POWER_MODE_OSC_FREQUENCY = 2, /*!< Crystal clock mode            */

    POWER_MODE_SLEEP = 998,       /*!< sleep mode                */
    POWER_MODE_DEEP_SLEEP = 999,  /*!< Deep sleep mode            */
}power_mode_t;

void register_lowpower_user_fn(void * enter_lowpower_fn,void * exit_lowpower_fn);
power_mode_t power_mode_switch(power_mode_t power_mode);
power_mode_t get_curr_power_mode(void);

/** @} */

#ifdef __cplusplus
}
#endif

#endif /* _CI13LC_LOWPOWER_H_ */
