#ifndef _M_UART_H_
#define _M_UART_H_

#include <stdbool.h>
#include <stdint.h>

/* Generic UART: init, receive bytes, cut them into lines, send bytes. */

/* ISR context: one received byte. */
typedef bool (*m_uart_byte_handler_t)(uint8_t byte);

/* Task context: one complete line, NUL-terminated, without CR/LF. */
typedef void (*m_uart_line_handler_t)(const char *line, uint16_t len);

/* init.c */
bool m_uart_init(m_uart_byte_handler_t on_byte, m_uart_line_handler_t on_line);

/* rx.c: feed one byte from the RX task; calls on_line at each complete line. */
void m_uart_rx_init(m_uart_line_handler_t on_line);
void m_uart_receive_byte(uint8_t byte);

/* tx.c */
void m_uart_send(const uint8_t *data, uint16_t len);

/*
 * Debug log sink (LOG_ENABLE): plain text on UART1 TX (PA2), 115200 8N1. The
 * debugger (third_party/debugger) builds the lines; this only writes them.
 * Task context only.
 */
void m_uart_log_start(void);
void m_uart_log_write(const char *text, uint16_t len);

/*
 * APP_MIC_STREAM_LOG: UART1 carries the microphone stream, so the lines are
 * queued instead and the stream takes them frame by frame. Copies up to max
 * queued bytes to dst; *lost tells whether a line was dropped since the last
 * call. Task context only.
 */
uint16_t m_uart_log_take(uint8_t *dst, uint16_t max, bool *lost);

#endif /* _M_UART_H_ */
