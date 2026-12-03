#ifndef _DEBUGGER_H_
#define _DEBUGGER_H_

#include <stdbool.h>
#include <stdint.h>

/*
 * Tagged one-line debug log, same pattern as the Wi-Fi MCU firmware:
 *   [TAG] text              DBG_INFO
 *   [TAG][RX] raw           DBG_RX / DBG_TX: a frame as it is on the wire
 *   [TAG][DROP] text        DBG_DROP: input thrown away, and why
 *   [ERROR]: text, in[fn]   DBG_ERR
 * One call = one line, cut at DEBUGGER_LINE_MAX characters, ended by CR LF.
 * Task context only, never from an ISR. DEBUGGER_ENABLE 0 compiles every
 * DBG_* call away. The project sets both in its config header.
 */

#ifdef CI_CONFIG_FILE
#include CI_CONFIG_FILE
#endif

#ifndef DEBUGGER_ENABLE
#define DEBUGGER_ENABLE     0
#endif

#ifndef DEBUGGER_LINE_MAX
#define DEBUGGER_LINE_MAX   96U
#endif

/* Writes one whole line, CR LF included. */
typedef void (*debugger_write_t)(const char *text, uint16_t len);

void debugger_init(debugger_write_t write);
void debugger_set_on(bool on);
bool debugger_is_on(void);
void debugger_print(const char *tag, const char *dir, const char *format, ...)
    __attribute__((format(printf, 3, 4)));
void debugger_line(const char *tag, const char *dir, const char *text, uint16_t len);

#if DEBUGGER_ENABLE
#define DBG_INFO(tag, fmt, ...)    debugger_print((tag), NULL, " " fmt, ##__VA_ARGS__)
#define DBG_DROP(tag, fmt, ...)    debugger_print((tag), "DROP", " " fmt, ##__VA_ARGS__)
#define DBG_ERR(fmt, ...)          debugger_print("ERROR", NULL, ": " fmt ", in[%s]", ##__VA_ARGS__, __func__)
#define DBG_RX(tag, text, len)     debugger_line((tag), "RX", (text), (len))
#define DBG_TX(tag, text, len)     debugger_line((tag), "TX", (text), (len))
#else
#define DBG_INFO(tag, fmt, ...)    ((void)0)
#define DBG_DROP(tag, fmt, ...)    ((void)0)
#define DBG_ERR(fmt, ...)          ((void)0)
#define DBG_RX(tag, text, len)     ((void)0)
#define DBG_TX(tag, text, len)     ((void)0)
#endif

#endif /* _DEBUGGER_H_ */
