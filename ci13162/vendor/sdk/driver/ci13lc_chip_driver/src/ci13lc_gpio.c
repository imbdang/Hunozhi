/**
 * @file ci13lc_gpio.c
 * @brief  GPIOdriver file
 * @version 0.1
 * @date 2019-05-07
 *
 * @copyright Copyright (c) 2019  Chipintelli Technology Co., Ltd.
 *
 */
#include <stdlib.h>
#include "ci13lc_gpio.h"
#include "ci_log.h"

static gpio_irq_callback_list_t g_gpio_callback_list_root[6] =
{
    {NULL,NULL},{NULL,NULL},{NULL,NULL},{NULL,NULL},{NULL,NULL},{NULL,NULL}
};


/**
 * @brief GPIOController register definition
 */
typedef struct
{
	volatile uint32_t gpio_data[256];    /*!< 0x000-0x3FC data register */
	volatile uint32_t gpio_dir;          /*!< 0x400-0x404 input and output control register */
	volatile uint32_t gpio_is;           /*!< 0x404-0x408 Interrupt source (edge/level) register */
	volatile uint32_t gpio_ibe;          /*!< 0x408-0x40C Interrupt source dual edge trigger register */
	volatile uint32_t gpio_iev;          /*!< 0x40C-0x410 Interrupt event register */
	volatile uint32_t gpio_ie;           /*!< 0x410-0x414 interrupt mask register */
	volatile  uint32_t gpio_ris;          /*!< 0x414-0x418 Interrupt original status register */
	volatile  uint32_t gpio_mis;          /*!< 0x418-0x41C Interrupt mask status register */
	volatile uint32_t gpio_ic;           /*!< 0x41C-0x420 Interrupt clear register */
	volatile uint32_t gpio_afsel;        /*!< 0x420-0x424 mode control register */
}gpio_register_t;

/*--------------------The following API can operate one or more pins at the same time--------------------------------*/

/**
 * @brief Pin configured for output mode
 *
 * @param base :PA PB PC
 * @param pins :pin_0,pin_1...pin_7,pin_all; one or more
 */
void gpio_set_output_mode(gpio_base_t base,gpio_pin_t pins)
{
    gpio_register_t* gpio = (gpio_register_t*)base;
    gpio->gpio_dir |= pins;
}

/**
 * @brief Pin configured for input mode
 *
 * @param base :PA PB PC
 * @param pins :pin_0,pin_1...pin_7,pin_all; one or more
 */
void gpio_set_input_mode(gpio_base_t base,gpio_pin_t pins)
{
    gpio_register_t* gpio = (gpio_register_t*)base;
    gpio->gpio_dir &= ~pins;
}

/**
 * @brief Get pin input and output status
 *
 * @param base :PA PB PC
 * @param pins :pin_0,pin_1...pin_7,pin_all; one or more
 *
 * @return uint8_t :pin(0-7) corresponds to status bit(0-7), the output corresponding bit is 1, and the input corresponding bit is 0
 */
uint8_t gpio_get_direction_status(gpio_base_t base,gpio_pin_t pins)
{
    gpio_register_t* gpio = (gpio_register_t*)base;
    uint8_t status;
    status = gpio->gpio_dir & pins;
    return status;
}

/**
 * @brief Shield pin interrupt
 *
 * @param base :PA PB PC 
 * @param pins :pin_0,pin_1...pin_7,pin_all; one or more
 */
void gpio_irq_mask(gpio_base_t base,gpio_pin_t pins)
{
    gpio_register_t* gpio = (gpio_register_t*)base;
    gpio->gpio_ie &= ~pins;
}

/**
 * @brief Unmask pin interrupt
 *
 * @param base :PA PB PC
 * @param pins :pin_0,pin_1...pin_7,pin_all; one or more
 */
void gpio_irq_unmask(gpio_base_t base,gpio_pin_t pins)
{
    gpio_register_t* gpio = (gpio_register_t*)base;
    gpio->gpio_ie |= pins;
}

/**
 * @brief Set the interrupt triggering mode of the pin
 *
 * @param base :PA PB PC
 * @param pins :pin_0,pin_1...pin_7,pin_all; one or more
 * @param trigger :high_level_trigger、low_level_trigger、up_edges_trigger、
                    down_edges_trigger、both_edges_trigger
 */
void gpio_irq_trigger_config(gpio_base_t base,gpio_pin_t pins,
                            gpio_trigger_t trigger)
{
    gpio_register_t* gpio = (gpio_register_t*)base;
    switch(trigger)
    {
        case high_level_trigger:
        {
            gpio->gpio_iev |= pins;
            gpio->gpio_ibe &= ~(pins);
            gpio->gpio_is |= pins;
            break;
        }
        case low_level_trigger:
        {
            gpio->gpio_iev &= ~(pins);
            gpio->gpio_ibe &= ~(pins);
            gpio->gpio_is |= pins;
            break;
        }
        case up_edges_trigger:
        {
            gpio->gpio_iev |= pins;
            gpio->gpio_ibe &= ~(pins);
            gpio->gpio_is &= ~(pins);
            break;
        }
        case down_edges_trigger:
        {
            gpio->gpio_iev &= ~(pins);
            gpio->gpio_ibe &= ~(pins);
            gpio->gpio_is &= ~(pins);
            break;
        }
        case both_edges_trigger:
        {
            gpio->gpio_ibe |= pins;
            gpio->gpio_is &= ~(pins);
            break;
        }
    }
    gpio_irq_unmask(base,pins);
}

/**
 * @brief The pin outputs high level
 *
 * @param base :PA PB PC
 * @param pins :pin_0,pin_1...pin_7,pin_all; one or more
 */
void gpio_set_output_high_level(gpio_base_t base,gpio_pin_t pins)
{
    gpio_register_t* gpio = (gpio_register_t*)base;
    gpio->gpio_data[pins] = 0xFF;
}

/**
 * @brief The pin outputs low level
 *
 * @param base :PA PB PC
 * @param pins :pin_0,pin_1...pin_7,pin_all; one or more
 */
void gpio_set_output_low_level(gpio_base_t base,gpio_pin_t pins)
{
    gpio_register_t* gpio = (gpio_register_t*)base;
    gpio->gpio_data[pins] = 0x0;
}

/**
 * @brief Get the pin input level
 *
 * @param base :PA PB PC
 * @param pins :pin_0,pin_1...pin_7,pin_all; one or more
 *
 * @return uint8_t :pin(0-7) corresponds to the bit(0-7) of value. The high level corresponds to bit 1 and the low level corresponds to bit 0.
 */
uint8_t gpio_get_input_level(gpio_base_t base,gpio_pin_t pins)
{
    gpio_register_t* gpio = (gpio_register_t*)base;
    uint8_t value;
    value = gpio->gpio_data[pins];
    return value;
}

/*-----------------------The following API only operates one pin at a time---------------------------*/

/**
 * @brief Get the input and output status of a certain pin
 *
 * @param base :PA PB PC
 * @param pins :pin_0,pin_1...pin_7; one of
 *
 * @return uint8_t :output:1 input:0
 */
uint8_t gpio_get_direction_status_single(gpio_base_t base,gpio_pin_t pins)
{
    gpio_register_t* gpio = (gpio_register_t*)base;
    uint8_t status;
    status = gpio->gpio_dir & pins;
    return (status?1:0);
}

/**
 * @brief Get the state of a pin before interrupt masking
 *
 * @param base :PA PB PC
 * @param pins :pin_0,pin_1...pin_7; one of
 *
 * @return uint8_t : 1 if there is an interrupt, 0 if there is no interrupt
 */
uint8_t gpio_get_irq_raw_status_single(gpio_base_t base,gpio_pin_t pins)
{
    gpio_register_t* gpio = (gpio_register_t*)base;
    uint8_t status;
    status = gpio->gpio_ris & pins;
    return (status?1:0);
}

/**
 * @brief Get the status of a certain pin after interrupt masking
 *
 * @param base :PA PB PC
 * @param pins :pin_0,pin_1...pin_7; one of
 *
 * @return uint8_t : No masking is 1, masking is 0
 */
uint8_t gpio_get_irq_mask_status_single(gpio_base_t base,gpio_pin_t pins)
{
    gpio_register_t* gpio = (gpio_register_t*)base;
    uint8_t status;
    status = gpio->gpio_mis & pins;
    return (status?1:0);
}

/**
 * @brief Clear the interrupt of a certain pin
 *
 * @param base :PA PB PC
 * @param pins :pin_0,pin_1...pin_7; one of
 */
void gpio_clear_irq_single(gpio_base_t base,gpio_pin_t pins)
{
    gpio_register_t* gpio = (gpio_register_t*)base;
    gpio->gpio_ic |= pins;
}

/**
 * @brief The output level of a certain pin
 *
 * @param base :PA PB PC
 * @param pins :pin_0,pin_1...pin_7; one of
 * @param level :1: Output high level 0: Output low level
 */
void gpio_set_output_level_single(gpio_base_t base,gpio_pin_t pins,uint8_t level)
{
    gpio_register_t* gpio = (gpio_register_t*)base;
    gpio->gpio_data[pins] = (level?0xFF:0x0);
}

/**
 * @brief Get the input level of a certain pin
 *
 * @param base :PA PB PC
 * @param pins :pin_0,pin_1...pin_7; one of
 *
 * @return uint8_t :High level: 1 Low level: 0
 */
uint8_t gpio_get_input_level_single(gpio_base_t base,gpio_pin_t pins)
{
    gpio_register_t* gpio = (gpio_register_t*)base;
    uint8_t value;
    value = gpio->gpio_data[pins] & pins;
    return (value?1:0);
}


/**
 * @brief gpioInterrupt callback function linked list registration node
 *
 * @param gpio_irq_callback_list Linked list root node
 * @param gpio_irq_callback_node Register node
 */
static void gpio_callback_add_node_in_list(gpio_irq_callback_list_t* gpio_irq_callback_list, gpio_irq_callback_list_t* gpio_irq_callback_node)
{
    gpio_irq_callback_list_t *list  = gpio_irq_callback_list;
    if(list->gpio_irq_callback == NULL)
    {
        *list = *gpio_irq_callback_node;
        return;
    }
    for( ; list->next != NULL ;list = list->next);
    list->next = gpio_irq_callback_node;
}


/**
 * @brief Search the linked list and call the interrupt callback function
 *
 * @param gpio_irq_callback_list Linked list root node
 */
static void call_irq_callback(gpio_irq_callback_list_t* gpio_irq_callback_list)
{
    gpio_irq_callback_list_t *list  = gpio_irq_callback_list;

    do
    {
        if(list->gpio_irq_callback != NULL)
        {
            list->gpio_irq_callback();
        }
        list = list->next;
    }while(list != NULL);
}


/**
 * @brief Register interrupt callback function
 *
 * @param base :PA,PB,PC
 * @param gpio_irq_callback_node Interrupt callback function node
 */
void registe_gpio_callback(gpio_base_t base, gpio_irq_callback_list_t *gpio_irq_callback_node)
{
    switch (base)
    {
        case PC:
        {
            gpio_callback_add_node_in_list(&g_gpio_callback_list_root[2], gpio_irq_callback_node);
            break;
        }
        case PB:
        {
            gpio_callback_add_node_in_list(&g_gpio_callback_list_root[1], gpio_irq_callback_node);
            break;
        }
        case PA:
        {
            gpio_callback_add_node_in_list(&g_gpio_callback_list_root[0], gpio_irq_callback_node);
            break;
        }
    }
}

/*--------------------------------The following API is the interrupt processing function---------------------------------*/

void GPIO_IRQ_Default_proc(gpio_base_t base, int gpio_port_index)
{
	call_irq_callback(&g_gpio_callback_list_root[gpio_port_index]);
	for (int i = 0; i < 8; i++)
	{
		if(gpio_get_irq_mask_status_single(base,(0x1<<i)))
		{
			gpio_clear_irq_single(base,(0x1<<i));
			//ci_loginfo(LOG_GPIO_DRIVER,"GPIO%d Pin%d IRQ\n", gpio_port_index, i);
		}
	}
}

/**
 * @brief PAInterrupt handler
 *
 */
void PA_IRQHandler(void)
{
	GPIO_IRQ_Default_proc(PA, 0);
}

/**
 * @brief PBInterrupt handler
 *
 */
void PB_IRQHandler(void)
{
	GPIO_IRQ_Default_proc(PB, 1);
}

/**
 * @brief PCInterrupt handler
 *
 */
void PC_IRQHandler(void)
{
	GPIO_IRQ_Default_proc(PC, 2);
}
