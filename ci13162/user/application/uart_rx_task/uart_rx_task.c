#include "task_list.h"
#include "uart_rx_task.h"

#include "main_audio.h"
#include "m_uart.h"
#include "debugger.h"

#if DEBUGGER_ENABLE
static volatile uint16_t s_rx_drop = 0;    /* bytes lost to a full mailbox, from the ISR */
#endif

bool uart_rx_task_post_isr(uint8_t byte)
{
    BaseType_t woken = pdFALSE;

    if (main_audio_rx_isr(byte))    /* raw reply to CMD_AUDIO_REQ, not part of a line */
    {
        return true;
    }
    if (!task_post_isr(APP_TASK_UART_RX_ID, &byte, &woken))
    {
#if DEBUGGER_ENABLE
        if (s_rx_drop < UINT16_MAX)
        {
            s_rx_drop++;
        }
#endif
        return false;
    }
    portYIELD_FROM_ISR(woken);
    return true;
}

void uart_rx_task(void *argument)
{
    uint8_t byte;

    (void)argument;

    while (1)
    {
        if (task_receive(APP_TASK_UART_RX_ID, &byte, UINT32_MAX))
        {
#if DEBUGGER_ENABLE
            if (s_rx_drop != 0U)
            {
                uint16_t dropped;

                taskENTER_CRITICAL();
                dropped = s_rx_drop;
                s_rx_drop = 0U;
                taskEXIT_CRITICAL();
                DBG_DROP("UART", "rx queue full, %u bytes", (unsigned int)dropped);
            }
#endif
            m_uart_receive_byte(byte);
        }
    }
}
