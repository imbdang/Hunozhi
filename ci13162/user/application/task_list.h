#ifndef _TASK_LIST_H_
#define _TASK_LIST_H_

#include <stdbool.h>
#include <stdint.h>

#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"

#include "app_config.h"

typedef enum
{
    APP_TASK_MAIN_ID = 0,   /**< FSM, ASR results, MCU commands */
    APP_TASK_UART_RX_ID,    /**< UART0 bytes from the ISR -> JSON frames */

    APP_TASK_LIST_LEN
} app_task_id_t;

typedef void (*app_task_entry_t)(void *argument);

typedef struct
{
    /* public interface */
    app_task_id_t id;
    uint8_t priority;
    app_task_entry_t entry;
    uint16_t stack_words;
    uint8_t mailbox_depth;      /**< 0: the task has no mailbox */
    uint8_t mailbox_item_size;  /**< bytes per mailbox item */
    const char *info;

    /* private interface, filled by task_list_start() */
    QueueHandle_t mailbox;
    TaskHandle_t handle;
} app_task_t;

extern app_task_t task_list[APP_TASK_LIST_LEN];

/**
 * Create every mailbox, run the shared init (task_init), then create every
 * task. A task may post to any mailbox from its first instruction.
 */
bool task_list_start(void);

/** Copy one item into a task's mailbox; never blocks. */
bool task_post(app_task_id_t dst, const void *item);

/** ISR variant of task_post(); sets *woken when a context switch is due. */
bool task_post_isr(app_task_id_t dst, const void *item, BaseType_t *woken);

/** Take one item from the caller's own mailbox. UINT32_MAX waits forever. */
bool task_receive(app_task_id_t self, void *item, uint32_t wait_ms);

#endif /* _TASK_LIST_H_ */
