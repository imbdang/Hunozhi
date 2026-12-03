#include <stddef.h>

#include "m_uart.h"
#include "debugger.h"

#define M_UART_RX_LINE_LEN  128U

static m_uart_line_handler_t s_on_line = NULL;
static char s_rx[M_UART_RX_LINE_LEN];
static uint16_t s_rx_len = 0;
static bool s_rx_overflow = false;

void m_uart_rx_init(m_uart_line_handler_t on_line)
{
    s_on_line = on_line;
    s_rx_len = 0;
    s_rx_overflow = false;
}

void m_uart_receive_byte(uint8_t byte)
{
    if (byte == '\r')
    {
        return;
    }
    if (byte == '\n')
    {
        if (!s_rx_overflow && (s_rx_len != 0U) && (s_on_line != NULL))
        {
            s_rx[s_rx_len] = '\0';
            DBG_RX("UART", s_rx, s_rx_len);
            s_on_line(s_rx, s_rx_len);
        }
        s_rx_len = 0;
        s_rx_overflow = false;
        return;
    }
    if (s_rx_overflow)
    {
        return;
    }
    if (s_rx_len >= (M_UART_RX_LINE_LEN - 1U))
    {
        s_rx_len = 0;
        s_rx_overflow = true;
        DBG_DROP("UART", "line over %u chars", (unsigned int)(M_UART_RX_LINE_LEN - 1U));
        return;
    }
    s_rx[s_rx_len++] = (char)byte;
}
