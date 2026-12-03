#include <stddef.h>
#include <stdint.h>

#include "sdk_default_config.h"
#include "ci13lc_uart.h"
#include "m_uart.h"
#include "debugger.h"
#if LOG_ENABLE
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "board.h"
#include "ci_dpmu.h"
#endif

static UART_TypeDef *const s_uart = (UART_TypeDef *)COMMAND_UART_NUMBER;

void m_uart_send(const uint8_t *data, uint16_t len)
{
    uint16_t i;

    if (data == NULL)
    {
        return;
    }
    DBG_TX("UART", (const char *)data, len);
    for (i = 0; i < len; i++)
    {
        UartPollingSenddata(s_uart, data[i]);
    }
}

#if LOG_ENABLE && APP_MIC_STREAM_LOG
/*
 * The log rides in the microphone stream (APP_MIC_STREAM_ENABLE): UART1 sends
 * audio, so lines wait here and audio_pre_rslt_out.c puts up to 314 bytes of
 * them into the second channel of each 10 ms frame. A line that does not fit
 * is dropped whole and the frame says so. Task context only.
 */
#define M_UART_LOG_RING     2048U   /* power of two */

static uint8_t s_ring[M_UART_LOG_RING];
static uint16_t s_head = 0U;        /* next byte to write */
static uint16_t s_tail = 0U;        /* next byte to read */
static bool s_lost = false;

void m_uart_log_start(void)
{
}

void m_uart_log_write(const char *text, uint16_t len)
{
    uint16_t used;
    uint16_t i;

    if (text == NULL)
    {
        return;
    }
    taskENTER_CRITICAL();
    used = (uint16_t)((s_head - s_tail) & (M_UART_LOG_RING - 1U));
    if (len > (uint16_t)(M_UART_LOG_RING - 1U - used))
    {
        s_lost = true;
    }
    else
    {
        for (i = 0; i < len; i++)
        {
            s_ring[s_head] = (uint8_t)text[i];
            s_head = (uint16_t)((s_head + 1U) & (M_UART_LOG_RING - 1U));
        }
    }
    taskEXIT_CRITICAL();
}

uint16_t m_uart_log_take(uint8_t *dst, uint16_t max, bool *lost)
{
    uint16_t n = 0U;

    taskENTER_CRITICAL();
    while ((n < max) && (s_tail != s_head))
    {
        dst[n++] = s_ring[s_tail];
        s_tail = (uint16_t)((s_tail + 1U) & (M_UART_LOG_RING - 1U));
    }
    *lost = s_lost;
    s_lost = false;
    taskEXIT_CRITICAL();
    return n;
}

#elif LOG_ENABLE
/* Any task may log; the lock keeps each line whole. */
static SemaphoreHandle_t s_log_lock = NULL;

/* UART1 TX only: one wire on PA2. PA3 is not touched. */
void m_uart_log_start(void)
{
    if (s_log_lock != NULL)
    {
        return;
    }
    s_log_lock = xSemaphoreCreateMutex();
    UARTPollingConfig(UART1, UART_BaudRate115200);
    dpmu_set_io_reuse(UART1_TX_PIN, UART1_TX_PIN_REUSE);
    dpmu_set_io_open_drain(UART1_TX_PIN, UART1_OPEN_DRAIN_EN);
    dpmu_set_io_pull(UART1_TX_PIN, UART1_TX_PULL);
}

void m_uart_log_write(const char *text, uint16_t len)
{
    uint16_t i;

    if ((s_log_lock == NULL) || (text == NULL))
    {
        return;
    }
    if (xSemaphoreTake(s_log_lock, portMAX_DELAY) == pdTRUE)
    {
        for (i = 0; i < len; i++)
        {
            UartPollingSenddata(UART1, (uint8_t)text[i]);
        }
        (void)xSemaphoreGive(s_log_lock);
    }
}
#endif
