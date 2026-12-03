#ifndef _UART_RX_TASK_H_
#define _UART_RX_TASK_H_

#include <stdbool.h>
#include <stdint.h>

#include "app_config.h"

#define UART_RX_MAILBOX_DEPTH  128U

void uart_rx_task(void *argument);

/* m_uart RX interrupt callback: one byte into the uart_rx_task mailbox. */
bool uart_rx_task_post_isr(uint8_t byte);

#endif /* _UART_RX_TASK_H_ */
