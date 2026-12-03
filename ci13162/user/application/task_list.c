#include <stddef.h>

#include "task_list.h"
#include "main_task.h"
#include "process.h"
#include "uart_rx_task.h"

#include "glue.h"
#include "m_uart.h"
#include "debugger.h"

app_task_t task_list[APP_TASK_LIST_LEN] =
{
    /* id                   pri  entry          stack  depth                    item size                    info */
    {APP_TASK_MAIN_ID,      4U,  main_task,     1024U, MAIN_TASK_MAILBOX_DEPTH, (uint8_t)sizeof(main_msg_t), "main"},
    {APP_TASK_UART_RX_ID,   4U,  uart_rx_task,  320U,  UART_RX_MAILBOX_DEPTH,   (uint8_t)sizeof(uint8_t),    "uart_rx"},
};


static bool task_init(void)
{
#if DEBUGGER_ENABLE
    debugger_init(m_uart_log_write);
#endif
    glue_init();

    return m_uart_init(uart_rx_task_post_isr, process_on_line);
}

bool task_post(app_task_id_t dst, const void *item)
{
    return (dst < APP_TASK_LIST_LEN) &&
           (task_list[dst].mailbox != NULL) &&
           (item != NULL) &&
           (xQueueSend(task_list[dst].mailbox, item, 0) == pdTRUE);
}

bool task_post_isr(app_task_id_t dst, const void *item, BaseType_t *woken)
{
    return (dst < APP_TASK_LIST_LEN) &&
           (task_list[dst].mailbox != NULL) &&
           (item != NULL) &&
           (xQueueSendFromISR(task_list[dst].mailbox, item, woken) == pdTRUE);
}

bool task_receive(app_task_id_t self, void *item, uint32_t wait_ms)
{
    TickType_t ticks;

    if ((self >= APP_TASK_LIST_LEN) || (task_list[self].mailbox == NULL) ||
        (item == NULL))
    {
        return false;
    }

    ticks = (wait_ms == UINT32_MAX) ? portMAX_DELAY : pdMS_TO_TICKS(wait_ms);
    return xQueueReceive(task_list[self].mailbox, item, ticks) == pdTRUE;
}

bool task_list_start(void)
{
    size_t i;

    for (i = 0; i < APP_TASK_LIST_LEN; i++)
    {
        configASSERT(task_list[i].id == (app_task_id_t)i);
        if (task_list[i].mailbox_depth == 0U)
        {
            continue;
        }
        task_list[i].mailbox = xQueueCreate(task_list[i].mailbox_depth,
                                            task_list[i].mailbox_item_size);
        if (task_list[i].mailbox == NULL)
        {
            return false;
        }
    }

    if (!task_init())
    {
        return false;
    }

    for (i = 0; i < APP_TASK_LIST_LEN; i++)
    {
        if (xTaskCreate(task_list[i].entry, task_list[i].info,
                        task_list[i].stack_words, NULL,
                        task_list[i].priority,
                        &task_list[i].handle) != pdPASS)
        {
            return false;
        }
    }
    return true;
}