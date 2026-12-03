/**
 * @file ci13lc_iwdg.c
 * @brief  Watchdog driver file
 * @version 0.1
 * @date 2019-04-03
 *
 * @copyright Copyright (c) 2019  Chipintelli Technology Co., Ltd.
 *
 */
#include "ci13lc_iwdg.h"
#include "ci_assert.h"
#include "ci_log.h"


typedef struct
{
	volatile unsigned int wdogload;	/*!< offect:0x00;Function: Counting initial value register */
	volatile unsigned int wdogvalue;   /*!< offect:0x04;Function: Count value register */
	volatile unsigned int wdogcontrol;	/*!< offect:0x08;Function: control register */
	volatile unsigned int wdogintclr;	/*!< offect:0x0c; Function: Interrupt clear register */
	volatile unsigned int wdogris;		/*!< offect:0x10;Function: Original interrupt status register */
	volatile unsigned int wdogmis;	    /*!< offect:0x14; Function: Mask interrupt status register */
	volatile unsigned int wdogloaden;
}iwdg_register_t;

#define WDOGLOCK_REG    (*(volatile unsigned int *)(HAL_IWDG_BASE + 0x0c00))
#define IWDG_UNLOCK_MAGIC_NUMBER (0x1ACCE551)
#define IWDG_LOCK_MAGIC_NUMBER (1)

#define IWDG_WRITE_UNLOCK (WDOGLOCK_REG = IWDG_UNLOCK_MAGIC_NUMBER)
#define IWDG_WRITE_LOCK (WDOGLOCK_REG = IWDG_LOCK_MAGIC_NUMBER)

/**
 * @brief iwdginitialization
 *
 * @param base Peripheral base address
 * @param init Initialization structure
 */
void iwdg_init(iwdg_base_t base,iwdg_init_t init)
{
    /* Function realization */
    iwdg_register_t* iwdg_p = (iwdg_register_t*)base;
    if(init.irq == iwdg_irqen_disable)
    {
        init.irq = iwdg_irqen_enable; /* Only when the interrupt is enabled can the count be normal. */
    }
    IWDG_WRITE_UNLOCK;
    iwdg_p->wdogload = init.count;/* Set count value */
    iwdg_p->wdogloaden = 0xffffffff;
    unsigned int temp = 0;
    temp = iwdg_p->wdogcontrol;
    temp &= ~(0x3 << 0);
    temp |= (init.irq << 0);
    temp |= (init.res << 1);
    iwdg_p->wdogcontrol = temp;/* Set interrupt and reset */
    IWDG_WRITE_LOCK;
}

//Only configure reset and interrupt
void iwdg_config_reset(iwdg_base_t base)
{
    /* Function realization */
    iwdg_register_t* iwdg_p = (iwdg_register_t*)base;
    IWDG_WRITE_UNLOCK;
    unsigned int temp = iwdg_p->wdogcontrol;
    temp &= ~(0x3 << 0);
    temp |= (0x1 << 0);
    temp |= (0x1 << 1);
    iwdg_p->wdogcontrol = temp;/* Set interrupt and reset */
    IWDG_WRITE_LOCK;
}

/**
 * @brief open iwdg
 *
 * @param base Peripheral base address
 */
void iwdg_open(iwdg_base_t base)
{
    /* Function realization */
    iwdg_register_t* iwdg_p = (iwdg_register_t*)base;
    IWDG_WRITE_UNLOCK;
    iwdg_p->wdogintclr = 0x1;/* Write any value to this register to clear the interrupt (or feed the dog), and then reload the count value */
    IWDG_WRITE_LOCK;
}

/**
 * @brief close iwdg
 *
 * @param base Peripheral base address
 */
void iwdg_close(iwdg_base_t base)
{
    /* Function realization */
    iwdg_register_t* iwdg_p = (iwdg_register_t*)base;
    IWDG_WRITE_UNLOCK;
    iwdg_p->wdogcontrol = 0;/* Set to disable interrupts and reset */
    IWDG_WRITE_LOCK;
}

/**
 * @brief Feed the dog function
 *
 * @param base Peripheral base address
 */
void iwdg_feed(iwdg_base_t base)
{
    /* Function realization */
    iwdg_register_t* iwdg_p = (iwdg_register_t*)base;
    IWDG_WRITE_UNLOCK;
    iwdg_p->wdogintclr = 0x1;/* Writing any value to this register clears the interrupt (or feeds the dog), and then reloads the count value.*/
    IWDG_WRITE_LOCK;
}


/*******************************************************************************
								Interrupt handler
*******************************************************************************/

/**
 * @brief Interrupt handler
 *
 */
void iwdg_irqhander(void)
{
    /* Function realization */
    iwdg_register_t* iwdg_p = (iwdg_register_t*)IWDG;
    IWDG_WRITE_UNLOCK;
    iwdg_p->wdogintclr = 0x1;/* Writing any value to this register clears the interrupt (or feeds the dog), and then reloads the count value.*/
    IWDG_WRITE_LOCK;
}

/***************** (C) COPYRIGHT Chipintelli Technology Co., Ltd. *****END OF FILE****/