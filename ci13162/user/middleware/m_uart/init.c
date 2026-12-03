#include <stddef.h>

#include "sdk_default_config.h"
#include "ci13lc_uart.h"
#include "ci_core_eclic.h"
#include "m_uart.h"

static UART_TypeDef *const s_uart = (UART_TypeDef *)COMMAND_UART_NUMBER;
static m_uart_byte_handler_t s_on_byte = NULL;

static void uart_irq_handler(void)
{
    if (s_uart->UARTMIS & (1UL << UART_RXInt))
    {
        while (!UART_FLAGSTAT(s_uart, UART_RXFE))
        {
            uint8_t byte = UART_RXDATA(s_uart);

            if (s_on_byte != NULL)
            {
                (void)s_on_byte(byte);
            }
        }
    }
    UART_IntClear(s_uart, UART_AllInt);
}

bool m_uart_init(m_uart_byte_handler_t on_byte, m_uart_line_handler_t on_line)
{
    if ((on_byte == NULL) || (on_line == NULL))
    {
        return false;
    }
    s_on_byte = on_byte;
    m_uart_rx_init(on_line);
#if LOG_ENABLE
    m_uart_log_start();
#endif

#if COMMAND_UART_NUMBER == HAL_UART0_BASE
    __eclic_irq_set_vector(UART0_IRQn, (int32_t)uart_irq_handler);
#elif COMMAND_UART_NUMBER == HAL_UART1_BASE
    __eclic_irq_set_vector(UART1_IRQn, (int32_t)uart_irq_handler);
#elif COMMAND_UART_NUMBER == HAL_UART2_BASE
    __eclic_irq_set_vector(UART2_IRQn, (int32_t)uart_irq_handler);
#else
#error "Unsupported COMMAND_UART_NUMBER"
#endif
    UARTInterruptConfig(s_uart, COMMAND_UART_BAUDRATE);
    return true;
}
