/**
 * @file ci13lc_gpio.h
 * @brief  GPIOdriver file
 * @version 0.1
 * @date 2019-05-07
 *
 * @copyright Copyright (c) 2019  Chipintelli Technology Co., Ltd.
 *
 */

#ifndef _CI13LC_GPIO_H
#define _CI13LC_GPIO_H

#include "ci_system.h"
#include "ci_scu.h"

/**
 * @ingroup ci13lc_chip_driver
 * @defgroup ci13lc_gpio 
 * @brief CI13LCChip GPIO driver
 * @{
 */

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief GPIOController definition
 */
typedef enum
{
    PA = HAL_PA_BASE,/*!< PA controller */
    PB = HAL_PB_BASE,/*!< PB controller */
    PC = HAL_PC_BASE,/*!< PC controller */
}gpio_base_t;

/**
 * @brief GPIO pin definition
 */
typedef enum
{
    pin_0 = (0x1 << 0),/*!< Pin0 */
    pin_1 = (0x1 << 1),/*!< Pin1 */
    pin_2 = (0x1 << 2),/*!< Pin2 pin */
    pin_3 = (0x1 << 3),/*!< Pin3 pin */
    pin_4 = (0x1 << 4),/*!< Pin4 pin */
    pin_5 = (0x1 << 5),/*!< Pin5 pin */
    pin_6 = (0x1 << 6),/*!< Pin6 pin */
    pin_7 = (0x1 << 7),/*!< Pin7 pin */
    pin_all = 0xFF,/*!< All Pins */
}gpio_pin_t;

/**
 * @brief GPIOInterrupt trigger mode definition
 */
typedef enum
{
    high_level_trigger       = 1,/*!< High level trigger interrupt */
    low_level_trigger        = 2,/*!< Low level trigger interrupt */
    up_edges_trigger         = 3,/*!< rising edge trigger interrupt */
    down_edges_trigger       = 4,/*!< Falling edge trigger interrupt */
    both_edges_trigger       = 5,/*!< Bi-edge triggered interrupt */
}gpio_trigger_t;

/**
 * @brief GPIOinformation
 */
typedef struct
{
    gpio_base_t base;/*!< GPIO base address */
    gpio_pin_t pin;/*!< GPIO pin */
}gpio_info_t;

typedef void(*gpio_irq_callback_t)(void);

typedef struct gpio_irq_callback_list_s
{
    gpio_irq_callback_t gpio_irq_callback;
    struct gpio_irq_callback_list_s * next;
}gpio_irq_callback_list_t;

/*------------------The following API can operate one or more pins at the same time---------------------------------*/
void gpio_set_output_mode(gpio_base_t gpio,gpio_pin_t pins);
void gpio_set_input_mode(gpio_base_t gpio,gpio_pin_t pins);
uint8_t gpio_get_direction_status(gpio_base_t gpio,gpio_pin_t pins);
void gpio_irq_mask(gpio_base_t gpio,gpio_pin_t pins);
void gpio_irq_unmask(gpio_base_t gpio,gpio_pin_t pins);
void gpio_irq_trigger_config(gpio_base_t gpio,gpio_pin_t pins,gpio_trigger_t trigger);
void gpio_set_output_high_level(gpio_base_t gpio,gpio_pin_t pins);
void gpio_set_output_low_level(gpio_base_t gpio,gpio_pin_t pins);
uint8_t gpio_get_input_level(gpio_base_t gpio,gpio_pin_t pins);

/*-----------------------The following API only operates one pin at a time---------------------------*/
uint8_t gpio_get_direction_status_single(gpio_base_t gpio,gpio_pin_t pins);
uint8_t gpio_get_irq_raw_status_single(gpio_base_t gpio,gpio_pin_t pins);
uint8_t gpio_get_irq_mask_status_single(gpio_base_t gpio,gpio_pin_t pins);
void gpio_clear_irq_single(gpio_base_t gpio,gpio_pin_t pins);
void gpio_set_output_level_single(gpio_base_t gpio,gpio_pin_t pins,uint8_t level);
uint8_t gpio_get_input_level_single(gpio_base_t gpio,gpio_pin_t pins);

/*--------------------------------The following API is the interrupt processing function---------------------------------*/
void registe_gpio_callback(gpio_base_t base, gpio_irq_callback_list_t *gpio_irq_callback_node);
void PA_IRQHandler(void);
void PB_IRQHandler(void);
void PC_IRQHandler(void);

#ifdef __cplusplus
}
#endif

/**
 * @}
 */

#endif
