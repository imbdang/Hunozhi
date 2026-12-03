#include "aiio_ci13162_uart.h"

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <FreeRTOS.h>
#include <queue.h>
#include <semphr.h>
#include <stream_buffer.h>
#include <task.h>
#include <hosal_uart.h>
#include <bl602_glb.h>
#include <bl_gpio.h>
#include <bl_sys.h>

#include "aiio_ci13162_config.h"
#include "app_config.h"
#include "system_typedef.h"

extern void app_send_data(char *data, uint32_t length);

#define AIIO_CI13162_UART_INVALID_PIN           255U
#define AIIO_CI13162_UART_ISR_BUFFER_SIZE       64U
#define AIIO_CI13162_UART_READ_BUFFER_SIZE      64U
#define AIIO_CI13162_UART_PRINT_BUFFER_SIZE     96U
#define AIIO_CI13162_UART_TASK_STACK_DEPTH      768U
#define AIIO_CI13162_UART_TASK_PRIORITY         11U
#define AIIO_CI13162_UART_COMMAND_QUEUE_LENGTH  8U
#define AIIO_CI13162_UART_RX_TRIGGER_LEVEL      1U
/* 1: log every JSON frame sent to the CI13162 on the UART0 console. */
#ifndef AIIO_CI13162_UART_TRACE_ENABLE
#define AIIO_CI13162_UART_TRACE_ENABLE          DEBUG_ENABLE
#endif
#define AIIO_CI13162_UART_TX_IDLE_HOLD_MS       20U
#define AIIO_CI13162_VERSION_INITIAL_DELAY_MS   3000U
#define AIIO_CI13162_VERSION_RETRY_DELAY_MS     1000U
#define AIIO_CI13162_VERSION_MAX_ATTEMPTS       3U
#define AIIO_CI13162_VOLUME_LEVEL_MAX           7U

static const char s_aiio_ci13162_version_query[] = "{\"cmd\":3,\"data\":[]}\r\n";
static const char s_aiio_ci13162_volume_mute[] = "{\"cmd\":8,\"data\":[8]}\r\n";
static const char s_aiio_ci13162_volume_query[] = "{\"cmd\":11,\"data\":[]}\r\n";

// UART1 device owned by this driver; UART0 stays with the SDK log.
static hosal_uart_dev_t s_aiio_ci13162_uart;

typedef enum {
    AIIO_CI13162_CMD_RESET = 0,
    AIIO_CI13162_CMD_VERSION = 3,
    AIIO_CI13162_CMD_VOLUME = 8,
    AIIO_CI13162_CMD_VOLUME_INFO = 9,
    AIIO_CI13162_CMD_VOLUME_GET = 11,
    AIIO_CI13162_CMD_WAKE = 22,
    AIIO_CI13162_CMD_AUDIO_REQ = AIIO_CI13162_AUDIO_REQ,
    AIIO_CI13162_CMD_AUDIO_END = AIIO_CI13162_AUDIO_END,
} aiio_ci13162_command_t;

typedef enum {
    AIIO_CI13162_PARSE_OK = 0,
    AIIO_CI13162_PARSE_INVALID_ARGUMENT,
    AIIO_CI13162_PARSE_INVALID_FORMAT,
    AIIO_CI13162_PARSE_NUMBER_OVERFLOW,
    AIIO_CI13162_PARSE_UNKNOWN_COMMAND,
    AIIO_CI13162_PARSE_INVALID_DATA,
} aiio_ci13162_parse_result_t;

typedef struct {
    uint8_t command;
    uint8_t data_count;
    uint8_t data[AIIO_CI13162_DATA_MAX];
    uint32_t version;
} aiio_ci13162_message_t;

typedef struct {
    char line[AIIO_CI13162_UART_LINE_MAX];
    size_t length;
    uint8_t pending_carriage_return;
    uint8_t discarding;
} aiio_ci13162_line_assembler_t;

static StreamBufferHandle_t s_aiio_ci13162_rx_stream;
static StaticStreamBuffer_t s_aiio_ci13162_rx_stream_control;
static uint8_t s_aiio_ci13162_rx_stream_storage[AIIO_CI13162_UART_STREAM_SIZE];
static QueueHandle_t s_aiio_ci13162_command_queue;
static StaticQueue_t s_aiio_ci13162_command_queue_control;
static uint8_t s_aiio_ci13162_command_queue_storage[
    AIIO_CI13162_UART_COMMAND_QUEUE_LENGTH * sizeof(aiio_ci13162_message_t)];

#define AIIO_CI13162_UART_ERROR_QUEUE_LENGTH    4U

typedef struct {
    char raw[AIIO_CI13162_UART_LINE_MAX];
    const char *reason;
} aiio_ci13162_error_event_t;

static QueueHandle_t s_aiio_ci13162_error_queue;
static StaticQueue_t s_aiio_ci13162_error_queue_control;
static uint8_t s_aiio_ci13162_error_queue_storage[
    AIIO_CI13162_UART_ERROR_QUEUE_LENGTH * sizeof(aiio_ci13162_error_event_t)];
static StaticTask_t s_aiio_ci13162_task_control;
static StackType_t s_aiio_ci13162_task_stack[AIIO_CI13162_UART_TASK_STACK_DEPTH];
static volatile uint32_t s_aiio_ci13162_callback_count;
static volatile uint32_t s_aiio_ci13162_received_bytes;
static volatile uint32_t s_aiio_ci13162_dropped_bytes;
static uint32_t s_aiio_ci13162_voice_version;
static TickType_t s_aiio_ci13162_version_start_tick;
static TickType_t s_aiio_ci13162_version_last_query_tick;
static uint8_t s_aiio_ci13162_voice_version_valid;
static uint8_t s_aiio_ci13162_version_query_attempts;
static uint8_t s_aiio_ci13162_version_query_scheduled;
static uint8_t s_aiio_ci13162_volume;
static uint8_t s_aiio_ci13162_volume_valid;
static uint8_t s_aiio_ci13162_volume_muted;
static aiio_ci13162_volume_info_cb_t s_aiio_ci13162_volume_info_cb;
static aiio_ci13162_audio_cb_t s_aiio_ci13162_audio_cb;
static SemaphoreHandle_t s_aiio_ci13162_tx_mutex;
static StaticSemaphore_t s_aiio_ci13162_tx_mutex_control;

#if AIIO_CI13162_UART_TRACE_ENABLE == 1

// Flush one chunk of trace text to the UART0 console.
static void aiio_ci13162_trace_flush(char *text, size_t *text_length)
{
    if (*text_length > 0U) {
        printf("%.*s", (int)*text_length, text);
        *text_length = 0U;
    }
}

// Log raw bytes exchanged with the CI13162 as safe ASCII.
static void aiio_ci13162_trace_bytes(const char *direction,
                                     const uint8_t *data,
                                     size_t length)
{
    char text[AIIO_CI13162_UART_PRINT_BUFFER_SIZE];
    size_t text_length = 0U;
    size_t i;

    if ((direction == NULL) || (data == NULL) || (length == 0U)) {
        return;
    }

    printf("[CI13162][%s] %u Arr_Bytes: ", direction, (unsigned int)length);
    for (i = 0U; i < length; i++) {
        uint8_t value = data[i];

        if (text_length >= sizeof(text)) {
            aiio_ci13162_trace_flush(text, &text_length);
        }
        text[text_length++] = ((value >= 0x20U) && (value <= 0x7EU)) ? (char)value : '.';
    }
    aiio_ci13162_trace_flush(text, &text_length);
    printf("\r\n");
}

#endif

// Send UART bytes safely across multiple task contexts.
static int aiio_ci13162_uart_tx(const void *data, uint32_t length)
{
    int sent_length = -1;

    if ((data == NULL) || (length == 0U)) {
        return -1;
    }

    if (s_aiio_ci13162_tx_mutex != NULL) {
        if (xSemaphoreTake(s_aiio_ci13162_tx_mutex, pdMS_TO_TICKS(50U)) == pdTRUE) {
            sent_length = hosal_uart_send(&s_aiio_ci13162_uart, data, length);
            (void)xSemaphoreGive(s_aiio_ci13162_tx_mutex);
        }
    } else {
        sent_length = hosal_uart_send(&s_aiio_ci13162_uart, data, length);
    }

#if AIIO_CI13162_UART_TRACE_ENABLE == 1
    aiio_ci13162_trace_bytes("TX", (const uint8_t *)data, (size_t)length);
    /* rx_irq/rx_bytes stay 0 when nothing ever arrives on the RX pin. */
    printf("[CI13162][TX] sent=%d rx_irq=%lu rx_bytes=%lu\r\n",
           sent_length,
           (unsigned long)s_aiio_ci13162_callback_count,
           (unsigned long)s_aiio_ci13162_received_bytes);
#endif
    return sent_length;
}

// Atomically take the number of bytes dropped since the previous task check.
static uint32_t aiio_ci13162_take_dropped_bytes(void)
{
    uint32_t dropped_bytes;

    taskENTER_CRITICAL();
    dropped_bytes = s_aiio_ci13162_dropped_bytes;
    s_aiio_ci13162_dropped_bytes = 0U;
    taskEXIT_CRITICAL();
    return dropped_bytes;
}

static const char *aiio_ci13162_get_reject_reason(aiio_ci13162_parse_result_t result)
{
    static const char *const reasons[] = {
        "OK",
        "INVALID_ARGUMENT",
        "INVALID_FORMAT",
        "NUMBER_OVERFLOW",
        "UNKNOWN_COMMAND",
        "INVALID_DATA",
    };
    if ((uint32_t)result < (sizeof(reasons) / sizeof(reasons[0]))) {
        return reasons[result];
    }
    return "INTERNAL_ERROR";
}

// Queue an error report to be sent over MQTT cmd 299 in the application task context.
static void aiio_ci13162_queue_error_report(const char *raw_line, const char *reason)
{
    aiio_ci13162_error_event_t err_event;

    if ((s_aiio_ci13162_error_queue == NULL) || (raw_line == NULL) || (reason == NULL)) {
        return;
    }

    memset(&err_event, 0, sizeof(err_event));
    strncpy(err_event.raw, raw_line, sizeof(err_event.raw) - 1U);
    err_event.reason = reason;

    (void)xQueueSend(s_aiio_ci13162_error_queue, &err_event, 0U);
}

#if DEBUG_ENABLE == 1

// Send debug text on the UART0 log (printf), never on the CI13162 UART1.
static void aiio_ci13162_uart_send(const void *data, uint32_t length)
{
    if ((data == NULL) || (length == 0U)) {
        return;
    }

    printf("%.*s", (int)length, (const char *)data);
}

// Send a null-terminated debug string on the UART0 log (printf).
static void aiio_ci13162_uart_send_string(const char *text)
{
    if (text == NULL) {
        return;
    }

    aiio_ci13162_uart_send(text, (uint32_t)strlen(text));
}

// Print one complete CI13162 message as safe ASCII text.
static void aiio_ci13162_print_ascii(const uint8_t *data, size_t length)
{
    char output[AIIO_CI13162_UART_PRINT_BUFFER_SIZE];
    size_t output_length = 0U;
    size_t i;

    if ((data == NULL) || (length == 0U)) {
        return;
    }

    aiio_ci13162_uart_send_string("[CI13162][ASCII] ");

    for (i = 0U; i < length; i++) {
        uint8_t value = data[i];

        output[output_length++] = ((value >= 0x20U) && (value <= 0x7EU)) ? (char)value : '.';
        if (output_length == sizeof(output)) {
            aiio_ci13162_uart_send(output, (uint32_t)output_length);
            output_length = 0U;
        }
    }

    if (output_length > 0U) {
        aiio_ci13162_uart_send(output, (uint32_t)output_length);
    }
    aiio_ci13162_uart_send_string("\r\n");
}

// Report a rejected line without performing any command side effect.
static void aiio_ci13162_report_reject(aiio_ci13162_parse_result_t result)
{
    char output[80];
    const char *reason = aiio_ci13162_get_reject_reason(result);
    int output_length;

    output_length = snprintf(output, sizeof(output),
                             "[CI13162][REJECT] reason=%s\r\n", reason);
    if (output_length <= 0) {
        return;
    }
    if ((size_t)output_length >= sizeof(output)) {
        output_length = (int)(sizeof(output) - 1U);
    }

    aiio_ci13162_uart_send(output, (uint32_t)output_length);
}

// Report an overlong or malformed UART line.
static void aiio_ci13162_report_line_error(const char *reason)
{
    char output[80];
    int output_length;

    if (reason == NULL) {
        return;
    }

    output_length = snprintf(output, sizeof(output),
                             "[CI13162][REJECT] reason=%s\r\n", reason);
    if (output_length <= 0) {
        return;
    }
    if ((size_t)output_length >= sizeof(output)) {
        output_length = (int)(sizeof(output) - 1U);
    }

    aiio_ci13162_uart_send(output, (uint32_t)output_length);
}

// Report bytes discarded because the ISR stream buffer was full.
static void aiio_ci13162_report_dropped_bytes(uint32_t dropped_bytes)
{
    char output[64];
    int output_length;

    if (dropped_bytes == 0U) {
        return;
    }

    output_length = snprintf(output, sizeof(output),
                             "[CI13162][WARN] dropped %lu byte(s)\r\n",
                             (unsigned long)dropped_bytes);
    if (output_length <= 0) {
        return;
    }
    if ((size_t)output_length >= sizeof(output)) {
        output_length = (int)(sizeof(output) - 1U);
    }

    aiio_ci13162_uart_send(output, (uint32_t)output_length);
}

#endif

// Skip optional ASCII spacing between protocol tokens.
static void aiio_ci13162_skip_spaces(const char **cursor)
{
    if ((cursor == NULL) || (*cursor == NULL)) {
        return;
    }

    while ((**cursor == ' ') || (**cursor == '\t')) {
        (*cursor)++;
    }
}

// Match a protocol key with optional double quotes without mutating cursor on mismatch.
static uint8_t aiio_ci13162_match_key(const char **cursor, const char *key)
{
    const char *pos;
    size_t key_len;
    uint8_t quoted;

    if ((cursor == NULL) || (*cursor == NULL) || (key == NULL)) {
        return 0U;
    }

    pos = *cursor;
    quoted = (*pos == '"') ? 1U : 0U;
    if (quoted != 0U) {
        pos++;
    }

    key_len = strlen(key);
    if (strncmp(pos, key, key_len) != 0) {
        return 0U;
    }
    pos += key_len;

    if (quoted != 0U) {
        if (*pos != '"') {
            return 0U;
        }
        pos++;
    } else {
        if (((*pos >= 'a') && (*pos <= 'z')) ||
            ((*pos >= 'A') && (*pos <= 'Z')) ||
            ((*pos >= '0') && (*pos <= '9')) ||
            (*pos == '_')) {
            return 0U;
        }
    }

    *cursor = pos;
    return 1U;
}

// Parse one unsigned byte-sized decimal value.
static aiio_ci13162_parse_result_t aiio_ci13162_parse_uint8(const char **cursor, uint8_t *value)
{
    uint32_t parsed_value = 0U;
    uint8_t has_digit = 0U;

    if ((cursor == NULL) || (*cursor == NULL) || (value == NULL)) {
        return AIIO_CI13162_PARSE_INVALID_ARGUMENT;
    }

    while ((**cursor >= '0') && (**cursor <= '9')) {
        has_digit = 1U;
        parsed_value = (parsed_value * 10U) + (uint32_t)(**cursor - '0');
        if (parsed_value > UINT8_MAX) {
            return AIIO_CI13162_PARSE_NUMBER_OVERFLOW;
        }
        (*cursor)++;
    }

    if (has_digit == 0U) {
        return AIIO_CI13162_PARSE_INVALID_FORMAT;
    }

    *value = (uint8_t)parsed_value;
    return AIIO_CI13162_PARSE_OK;
}

// Parse one unsigned 32-bit decimal value.
static aiio_ci13162_parse_result_t aiio_ci13162_parse_uint32(const char **cursor, uint32_t *value)
{
    uint32_t parsed_value = 0U;
    uint8_t has_digit = 0U;

    if ((cursor == NULL) || (*cursor == NULL) || (value == NULL)) {
        return AIIO_CI13162_PARSE_INVALID_ARGUMENT;
    }

    while ((**cursor >= '0') && (**cursor <= '9')) {
        uint32_t digit = (uint32_t)(**cursor - '0');

        has_digit = 1U;
        if (parsed_value > (UINT32_MAX / 10U)) {
            return AIIO_CI13162_PARSE_NUMBER_OVERFLOW;
        }
        parsed_value *= 10U;
        if (parsed_value > (UINT32_MAX - digit)) {
            return AIIO_CI13162_PARSE_NUMBER_OVERFLOW;
        }
        parsed_value += digit;
        (*cursor)++;
    }

    if (has_digit == 0U) {
        return AIIO_CI13162_PARSE_INVALID_FORMAT;
    }

    *value = parsed_value;
    return AIIO_CI13162_PARSE_OK;
}

// Validate the command-specific data count and range.
static aiio_ci13162_parse_result_t aiio_ci13162_validate_message(
    const aiio_ci13162_message_t *message)
{
    if (message == NULL) {
        return AIIO_CI13162_PARSE_INVALID_ARGUMENT;
    }

    switch (message->command) {
        case AIIO_CI13162_CMD_RESET:
            return (message->data_count == 0U) ? AIIO_CI13162_PARSE_OK
                                               : AIIO_CI13162_PARSE_INVALID_DATA;

        case AIIO_CI13162_CMD_VERSION:
            return ((message->data_count == 1U) && (message->version > 0U))
                       ? AIIO_CI13162_PARSE_OK
                       : AIIO_CI13162_PARSE_INVALID_DATA;

        case AIIO_CI13162_CMD_VOLUME_INFO:
            return ((message->data_count == 3U) &&
                    (message->data[0] <= AIIO_CI13162_VOLUME_LEVEL_MAX) &&
                    (message->data[1] <= 1U) &&
                    (message->data[2] <= 1U))
                       ? AIIO_CI13162_PARSE_OK
                       : AIIO_CI13162_PARSE_INVALID_DATA;

        case AIIO_CI13162_CMD_WAKE:
            return (message->data_count == 1U) ? AIIO_CI13162_PARSE_OK
                                               : AIIO_CI13162_PARSE_INVALID_DATA;

        case AIIO_CI13162_CMD_AUDIO_REQ:
            return (message->data_count == 2U) ? AIIO_CI13162_PARSE_OK
                                               : AIIO_CI13162_PARSE_INVALID_DATA;

        case AIIO_CI13162_CMD_AUDIO_END:
            return (message->data_count == 0U) ? AIIO_CI13162_PARSE_OK
                                               : AIIO_CI13162_PARSE_INVALID_DATA;

        case AIIO_CI13162_CMD_VOLUME:
        case AIIO_CI13162_CMD_VOLUME_GET:
        default:
            return AIIO_CI13162_PARSE_UNKNOWN_COMMAND;
    }
}

// Parse the "data":[...] array of one line into message.
static aiio_ci13162_parse_result_t aiio_ci13162_parse_data(
    const char **cursor,
    uint8_t has_cmd,
    aiio_ci13162_message_t *message)
{
    aiio_ci13162_parse_result_t result;

    if (*(*cursor)++ != '[') {
        return AIIO_CI13162_PARSE_INVALID_FORMAT;
    }

    aiio_ci13162_skip_spaces(cursor);
    if (**cursor != ']') {
        while (**cursor != ']') {
            uint32_t val32 = 0U;

            if ((has_cmd != 0U) &&
                (message->command == AIIO_CI13162_CMD_RESET) &&
                (message->data_count >= 1U)) {
                return AIIO_CI13162_PARSE_INVALID_FORMAT;
            }

            if (message->data_count >= AIIO_CI13162_DATA_MAX) {
                return AIIO_CI13162_PARSE_INVALID_FORMAT;
            }

            result = aiio_ci13162_parse_uint32(cursor, &val32);
            if (result != AIIO_CI13162_PARSE_OK) {
                return result;
            }

            if (message->data_count == 0U) {
                message->version = val32;
            }
            if (val32 <= UINT8_MAX) {
                message->data[message->data_count] = (uint8_t)val32;
            } else {
                message->data[message->data_count] = 0U;
            }
            message->data_count++;

            aiio_ci13162_skip_spaces(cursor);
            if (**cursor != ',') {
                break;
            }
            (*cursor)++;
            aiio_ci13162_skip_spaces(cursor);
            if (**cursor == ']') {
                return AIIO_CI13162_PARSE_INVALID_FORMAT;
            }
        }
    }
    if (*(*cursor)++ != ']') {
        return AIIO_CI13162_PARSE_INVALID_FORMAT;
    }
    return AIIO_CI13162_PARSE_OK;
}

// Parse one complete CI13162 line without allocating memory.
static aiio_ci13162_parse_result_t aiio_ci13162_parse_line(
    const char *line,
    aiio_ci13162_message_t *message)
{
    const char *cursor = line;
    aiio_ci13162_parse_result_t result;
    uint8_t has_cmd = 0U;
    uint8_t has_data = 0U;

    if ((line == NULL) || (message == NULL)) {
        return AIIO_CI13162_PARSE_INVALID_ARGUMENT;
    }

    memset(message, 0, sizeof(*message));
    aiio_ci13162_skip_spaces(&cursor);
    if (*cursor++ != '{') {
        return AIIO_CI13162_PARSE_INVALID_FORMAT;
    }

    while (1) {
        aiio_ci13162_skip_spaces(&cursor);
        if (*cursor == '}') {
            break;
        }

        if (aiio_ci13162_match_key(&cursor, "cmd") != 0U) {
            if (has_cmd != 0U) {
                return AIIO_CI13162_PARSE_INVALID_FORMAT;
            }
            aiio_ci13162_skip_spaces(&cursor);
            if (*cursor++ != ':') {
                return AIIO_CI13162_PARSE_INVALID_FORMAT;
            }
            aiio_ci13162_skip_spaces(&cursor);
            result = aiio_ci13162_parse_uint8(&cursor, &message->command);
            if (result != AIIO_CI13162_PARSE_OK) {
                return result;
            }
            has_cmd = 1U;
        } else if (aiio_ci13162_match_key(&cursor, "data") != 0U) {
            if (has_data != 0U) {
                return AIIO_CI13162_PARSE_INVALID_FORMAT;
            }
            aiio_ci13162_skip_spaces(&cursor);
            if (*cursor++ != ':') {
                return AIIO_CI13162_PARSE_INVALID_FORMAT;
            }
            aiio_ci13162_skip_spaces(&cursor);
            result = aiio_ci13162_parse_data(&cursor, has_cmd, message);
            if (result != AIIO_CI13162_PARSE_OK) {
                return result;
            }
            has_data = 1U;
        } else {
            return AIIO_CI13162_PARSE_INVALID_FORMAT;
        }

        aiio_ci13162_skip_spaces(&cursor);
        if (*cursor == '}') {
            break;
        }
        if (*cursor++ != ',') {
            return AIIO_CI13162_PARSE_INVALID_FORMAT;
        }
    }

    if (*cursor++ != '}') {
        return AIIO_CI13162_PARSE_INVALID_FORMAT;
    }
    aiio_ci13162_skip_spaces(&cursor);
    if (*cursor != '\0') {
        return AIIO_CI13162_PARSE_INVALID_FORMAT;
    }

    if ((has_cmd == 0U) || (has_data == 0U)) {
        return AIIO_CI13162_PARSE_INVALID_FORMAT;
    }

    return aiio_ci13162_validate_message(message);
}

// Send the scheduled version query without blocking the application task.
static void aiio_ci13162_process_version_query(void)
{
    TickType_t current_tick;
    TickType_t reference_tick;
    TickType_t delay_tick;

    if ((s_aiio_ci13162_version_query_scheduled == 0U) ||
        (s_aiio_ci13162_voice_version_valid != 0U) ||
        (s_aiio_ci13162_version_query_attempts >= AIIO_CI13162_VERSION_MAX_ATTEMPTS)) {
        return;
    }

    current_tick = xTaskGetTickCount();
    if (s_aiio_ci13162_version_query_attempts == 0U) {
        reference_tick = s_aiio_ci13162_version_start_tick;
        delay_tick = pdMS_TO_TICKS(AIIO_CI13162_VERSION_INITIAL_DELAY_MS);
    } else {
        reference_tick = s_aiio_ci13162_version_last_query_tick;
        delay_tick = pdMS_TO_TICKS(AIIO_CI13162_VERSION_RETRY_DELAY_MS);
    }

    if ((TickType_t)(current_tick - reference_tick) < delay_tick) {
        return;
    }

    s_aiio_ci13162_version_last_query_tick = current_tick;
    s_aiio_ci13162_version_query_attempts++;
    (void)aiio_ci13162_uart_request_version();
}

// Queue one validated command for application-context dispatch.
static uint8_t aiio_ci13162_queue_message(const aiio_ci13162_message_t *message)
{
    if ((message == NULL) || (s_aiio_ci13162_command_queue == NULL)) {
        return 0U;
    }

    return (xQueueSend(s_aiio_ci13162_command_queue, message, 0U) == pdPASS) ? 1U : 0U;
}

// Hand an audio REQ/END to the application at once, in RX task context.
static void aiio_ci13162_dispatch_audio(const aiio_ci13162_message_t *message)
{
    uint16_t length = (uint16_t)(message->data[0] | ((uint16_t)message->data[1] << 8));

    if (s_aiio_ci13162_audio_cb != NULL) {
        s_aiio_ci13162_audio_cb(message->command, length);
    }
}

// Parse and queue one CRLF-delimited line.
static void aiio_ci13162_handle_line(char *line, size_t length)
{
    aiio_ci13162_message_t message;
    aiio_ci13162_parse_result_t result;

    if ((line == NULL) || (length == 0U) ||
        (length >= AIIO_CI13162_UART_LINE_MAX)) {
#if DEBUG_ENABLE == 1
        aiio_ci13162_report_line_error("EMPTY_OR_INVALID_LENGTH");
#endif
        if ((line != NULL) && (length > 0U)) {
            line[length] = '\0';
            aiio_ci13162_queue_error_report(line, "EMPTY_OR_INVALID_LENGTH");
        }
        return;
    }

    line[length] = '\0';
#if DEBUG_ENABLE == 1
    aiio_ci13162_print_ascii((const uint8_t *)line, length);
#endif

    result = aiio_ci13162_parse_line(line, &message);
    if (result != AIIO_CI13162_PARSE_OK) {
#if DEBUG_ENABLE == 1
        aiio_ci13162_report_reject(result);
#endif
        aiio_ci13162_queue_error_report(line, aiio_ci13162_get_reject_reason(result));
        return;
    }

    if ((message.command == AIIO_CI13162_CMD_AUDIO_REQ) ||
        (message.command == AIIO_CI13162_CMD_AUDIO_END)) {
        aiio_ci13162_dispatch_audio(&message);
        return;
    }

    if (aiio_ci13162_queue_message(&message) == 0U) {
#if DEBUG_ENABLE == 1
        aiio_ci13162_report_line_error("COMMAND_QUEUE_FULL");
#endif
    }
}

// Reset a line assembler after a complete or rejected frame.
static void aiio_ci13162_reset_assembler(aiio_ci13162_line_assembler_t *assembler)
{
    if (assembler == NULL) {
        return;
    }

    assembler->length = 0U;
    assembler->pending_carriage_return = 0U;
    assembler->discarding = 0U;
}

// Consume one byte and queue only lines terminated by CRLF.
static void aiio_ci13162_process_byte(
    aiio_ci13162_line_assembler_t *assembler,
    uint8_t value)
{
    if (assembler == NULL) {
        return;
    }

    if (assembler->discarding != 0U) {
        if ((assembler->pending_carriage_return != 0U) && (value == '\n')) {
            aiio_ci13162_reset_assembler(assembler);
            return;
        }
        assembler->pending_carriage_return = (value == '\r') ? 1U : 0U;
        return;
    }

    if (assembler->pending_carriage_return != 0U) {
        if (value == '\n') {
            aiio_ci13162_handle_line(assembler->line, assembler->length);
            aiio_ci13162_reset_assembler(assembler);
            return;
        }

        assembler->pending_carriage_return = 0U;
        if (assembler->length > 0U) {
            assembler->length = 0U;
            assembler->discarding = 1U;
            assembler->pending_carriage_return = (value == '\r') ? 1U : 0U;
#if DEBUG_ENABLE == 1
            aiio_ci13162_report_line_error("INVALID_TERMINATOR");
#endif
            return;
        }
    }

    if (value == '\r') {
        assembler->pending_carriage_return = 1U;
        return;
    }

    if (value == '\n') {
        assembler->length = 0U;
#if DEBUG_ENABLE == 1
        aiio_ci13162_report_line_error("LF_WITHOUT_CR");
#endif
        return;
    }

    if (value == '\0') {
        assembler->length = 0U;
        assembler->discarding = 1U;
#if DEBUG_ENABLE == 1
        aiio_ci13162_report_line_error("NON_ASCII_DATA");
#endif
        return;
    }

    if (assembler->length >= (AIIO_CI13162_UART_LINE_MAX - 1U)) {
        assembler->length = 0U;
        assembler->discarding = 1U;
#if DEBUG_ENABLE == 1
        aiio_ci13162_report_line_error("LINE_OVERFLOW");
#endif
        return;
    }

    assembler->line[assembler->length++] = (char)value;
}

// Drain the hardware RX FIFO into the application stream buffer.
static int aiio_ci13162_rx_callback(void *argument)
{
    uint8_t input[AIIO_CI13162_UART_ISR_BUFFER_SIZE];
    BaseType_t higher_priority_task_woken = pdFALSE;
    int received_length;
    size_t stored_length;

    (void)argument;
    s_aiio_ci13162_callback_count++;

    received_length = hosal_uart_receive(&s_aiio_ci13162_uart, input, sizeof(input));
    if ((received_length <= 0) || (s_aiio_ci13162_rx_stream == NULL)) {
        return 0;
    }

    s_aiio_ci13162_received_bytes += (uint32_t)received_length;
    stored_length = xStreamBufferSendFromISR(s_aiio_ci13162_rx_stream,
                                              input,
                                              (size_t)received_length,
                                              &higher_priority_task_woken);
    if (stored_length < (size_t)received_length) {
        s_aiio_ci13162_dropped_bytes += (uint32_t)((size_t)received_length - stored_length);
    }

    portYIELD_FROM_ISR(higher_priority_task_woken);
    return 0;
}

// Assemble and process CRLF-delimited voice commands outside interrupt context.
static void aiio_ci13162_uart_task(void *argument)
{
    aiio_ci13162_line_assembler_t assembler;
    uint8_t input[AIIO_CI13162_UART_READ_BUFFER_SIZE];

    (void)argument;
    memset(&assembler, 0, sizeof(assembler));

    while (1) {
        uint32_t dropped_bytes;
        size_t received_length;
        size_t i;

        received_length = xStreamBufferReceive(s_aiio_ci13162_rx_stream,
                                                input,
                                                sizeof(input),
                                                portMAX_DELAY);

        dropped_bytes = aiio_ci13162_take_dropped_bytes();
        if (dropped_bytes > 0U) {
            /* The stream has no marker for the exact gap position. Discard all
             * buffered bytes so a frame spanning the gap can never execute. */
            aiio_ci13162_reset_assembler(&assembler);
            assembler.discarding = 1U;
            taskENTER_CRITICAL();
            (void)xStreamBufferReset(s_aiio_ci13162_rx_stream);
            taskEXIT_CRITICAL();
#if DEBUG_ENABLE == 1
            aiio_ci13162_report_line_error("STREAM_DROP_RESYNC");
            aiio_ci13162_report_dropped_bytes(dropped_bytes);
#endif
            continue;
        }

        if (received_length == 0U) {
            continue;
        }

        for (i = 0U; i < received_length; i++) {
            aiio_ci13162_process_byte(&assembler, input[i]);
        }
    }
}

void aiio_ci13162_uart_hold_tx_idle(void)
{
    // Latch HIGH first so remux to GPIO cannot emit a start bit.
    bl_gpio_output_set((uint8_t)AIIO_CI13162_UART_TX_PIN, 1U);
    bl_gpio_enable_output((uint8_t)AIIO_CI13162_UART_TX_PIN, 1U, 0U);
    bl_gpio_output_set((uint8_t)AIIO_CI13162_UART_TX_PIN, 1U);
}

void aiio_ci13162_power_init(void)
{
    bl_gpio_output_set((uint8_t)AIIO_CI13162_POWER_PIN, 1U);
    bl_gpio_enable_output((uint8_t)AIIO_CI13162_POWER_PIN, 1U, 0U);
    bl_gpio_output_set((uint8_t)AIIO_CI13162_POWER_PIN, 1U);
}

// Create the RX stream, command/error queues and TX mutex.
static int32_t aiio_ci13162_create_objects(void)
{
    s_aiio_ci13162_rx_stream = xStreamBufferCreateStatic(
        sizeof(s_aiio_ci13162_rx_stream_storage),
        AIIO_CI13162_UART_RX_TRIGGER_LEVEL,
        s_aiio_ci13162_rx_stream_storage,
        &s_aiio_ci13162_rx_stream_control);
    if (s_aiio_ci13162_rx_stream == NULL) {
        return -1;
    }

    s_aiio_ci13162_command_queue = xQueueCreateStatic(
        AIIO_CI13162_UART_COMMAND_QUEUE_LENGTH,
        sizeof(aiio_ci13162_message_t),
        s_aiio_ci13162_command_queue_storage,
        &s_aiio_ci13162_command_queue_control);
    if (s_aiio_ci13162_command_queue == NULL) {
        return -1;
    }

    s_aiio_ci13162_error_queue = xQueueCreateStatic(
        AIIO_CI13162_UART_ERROR_QUEUE_LENGTH,
        sizeof(aiio_ci13162_error_event_t),
        s_aiio_ci13162_error_queue_storage,
        &s_aiio_ci13162_error_queue_control);
    if (s_aiio_ci13162_error_queue == NULL) {
        return -1;
    }

    s_aiio_ci13162_tx_mutex = xSemaphoreCreateMutexStatic(
        &s_aiio_ci13162_tx_mutex_control);
    if (s_aiio_ci13162_tx_mutex == NULL) {
        return -1;
    }
    return 0;
}

int32_t aiio_ci13162_uart_init(void)
{
    TaskHandle_t task_handle;

    aiio_ci13162_uart_hold_tx_idle();

    if ((AIIO_CI13162_UART_RX_PIN == AIIO_CI13162_UART_TX_PIN) ||
        (AIIO_CI13162_UART_RX_PIN == AIIO_CI13162_UART_INVALID_PIN) ||
        (AIIO_CI13162_UART_BAUD_RATE == 0U) ||
        (AIIO_CI13162_UART_STREAM_SIZE < 2U) ||
        (AIIO_CI13162_UART_LINE_MAX < 2U)) {
        return -1;
    }

    if (aiio_ci13162_create_objects() != 0) {
        return -1;
    }

    // Pin is already GPIO idle-high. Do not finalize first: UART_Disable
    // while the TX pin is still UART AF can drop TX and look like a BREAK.
    vTaskDelay(pdMS_TO_TICKS(AIIO_CI13162_UART_TX_IDLE_HOLD_MS));

    s_aiio_ci13162_uart.config.uart_id = AIIO_CI13162_UART_ID;
    s_aiio_ci13162_uart.config.tx_pin = AIIO_CI13162_UART_TX_PIN;
    s_aiio_ci13162_uart.config.rx_pin = AIIO_CI13162_UART_RX_PIN;
    s_aiio_ci13162_uart.config.cts_pin = AIIO_CI13162_UART_INVALID_PIN;
    s_aiio_ci13162_uart.config.rts_pin = AIIO_CI13162_UART_INVALID_PIN;
    s_aiio_ci13162_uart.config.baud_rate = AIIO_CI13162_UART_BAUD_RATE;
    s_aiio_ci13162_uart.config.data_width = HOSAL_DATA_WIDTH_8BIT;
    s_aiio_ci13162_uart.config.parity = HOSAL_NO_PARITY;
    s_aiio_ci13162_uart.config.stop_bits = HOSAL_STOP_BITS_1;
    s_aiio_ci13162_uart.config.flow_control = HOSAL_FLOW_CONTROL_DISABLED;
    s_aiio_ci13162_uart.config.mode = HOSAL_UART_MODE_INT;
    s_aiio_ci13162_uart.rx_cb = aiio_ci13162_rx_callback;
    s_aiio_ci13162_uart.p_rxarg = NULL;

    if (hosal_uart_init(&s_aiio_ci13162_uart) != 0)
    {
        return -1;
    }

    /* The TX-only log init (bfl_main: hosal_uart_init_only_tx) never claims UART
     * signal 7, so it keeps its reset value UART1_RXD (GLB_UART_SIG_SEL_0 reset
     * 0x76543210). hosal_uart_init also selects UART1_RXD on SIG(rx_pin % 8), so
     * UART1_RXD would be selected twice and UART1 no longer listens only to the
     * RX pin. Give SIG7 back to UART0_RXD (log RX pin GPIO7), as the old UART0
     * driver did. */
    if ((AIIO_CI13162_UART_RX_PIN % 8U) != 7U) {
        GLB_UART_Fun_Sel(GLB_UART_SIG_7, GLB_UART_SIG_FUN_UART0_RXD);
    }

    task_handle = xTaskCreateStatic(aiio_ci13162_uart_task,
                                    "ci13162_uart",
                                    AIIO_CI13162_UART_TASK_STACK_DEPTH,
                                    NULL,
                                    AIIO_CI13162_UART_TASK_PRIORITY,
                                    s_aiio_ci13162_task_stack,
                                    &s_aiio_ci13162_task_control);
    if (task_handle == NULL)
    {
        hosal_uart_finalize(&s_aiio_ci13162_uart);
        return -1;
    }

    s_aiio_ci13162_voice_version = 0U;
    s_aiio_ci13162_voice_version_valid = 0U;
    s_aiio_ci13162_version_query_attempts = 0U;
    s_aiio_ci13162_version_last_query_tick = 0U;
    s_aiio_ci13162_version_start_tick = xTaskGetTickCount();
    s_aiio_ci13162_version_query_scheduled = 1U;
    s_aiio_ci13162_volume = 0U;
    s_aiio_ci13162_volume_valid = 0U;
    s_aiio_ci13162_volume_muted = 0U;

#if DEBUG_ENABLE == 1
    {
        char output[80];
        int output_length;

        output_length = snprintf(output,
                                 sizeof(output),
                                 "[CI13162] UART%u TX GPIO%u RX GPIO%u, %lu 8N1 ready\r\n",
                                 (unsigned int)AIIO_CI13162_UART_ID,
                                 (unsigned int)AIIO_CI13162_UART_TX_PIN,
                                 (unsigned int)AIIO_CI13162_UART_RX_PIN,
                                 (unsigned long)AIIO_CI13162_UART_BAUD_RATE);
        if (output_length > 0) {
            if ((size_t)output_length >= sizeof(output)) {
                output_length = (int)(sizeof(output) - 1U);
            }
            aiio_ci13162_uart_send(output, (uint32_t)output_length);
        }
    }
#endif
    return 0;
}

static void aiio_ci13162_publish_error_mqtt(const char *raw_line, const char *reason)
{
    char escaped[AIIO_CI13162_UART_LINE_MAX * 2U];
    char payload[256];
    size_t e_idx = 0U;
    int len;

    if ((raw_line == NULL) || (reason == NULL)) {
        return;
    }

    for (size_t i = 0U; (raw_line[i] != '\0') && (e_idx < (sizeof(escaped) - 2U)); i++) {
        if ((raw_line[i] == '"') || (raw_line[i] == '\\')) {
            escaped[e_idx++] = '\\';
        }
        escaped[e_idx++] = raw_line[i];
    }
    escaped[e_idx] = '\0';

    len = snprintf(payload, sizeof(payload),
                   "{\"%s\":299,\"raw\":\"%s\",\"reason\":\"%s\"}",
                   gs_dev_type[device_type], escaped, reason);
    if ((len > 0) && ((size_t)len < sizeof(payload))) {
        os_trace("[CI13162][MQTT_ERR] Publish cmd 299: %s\r\n", payload);
        app_send_data(payload, (uint32_t)len);
    }
}

void aiio_ci13162_uart_process(void)
{
    aiio_ci13162_message_t message;
    aiio_ci13162_error_event_t err_event;

    while ((s_aiio_ci13162_error_queue != NULL) &&
           (xQueueReceive(s_aiio_ci13162_error_queue, &err_event, 0U) == pdPASS)) {
        aiio_ci13162_publish_error_mqtt(err_event.raw, err_event.reason);
    }

    if (s_aiio_ci13162_command_queue == NULL) {
        return;
    }

    while (xQueueReceive(s_aiio_ci13162_command_queue, &message, 0U) == pdPASS) {
        switch (message.command) {
            case AIIO_CI13162_CMD_VERSION:
                s_aiio_ci13162_voice_version = message.version;
                s_aiio_ci13162_voice_version_valid = 1U;
                s_aiio_ci13162_version_query_scheduled = 0U;
                os_trace("[CI13162] version=%lu\r\n", (unsigned long)message.version);
                break;

            case AIIO_CI13162_CMD_VOLUME_INFO:
                s_aiio_ci13162_volume = message.data[0];
                s_aiio_ci13162_volume_muted = message.data[2];
                s_aiio_ci13162_volume_valid = 1U;
                if (s_aiio_ci13162_volume_info_cb != NULL) {
                    s_aiio_ci13162_volume_info_cb(message.data[0], message.data[1],
                                                  message.data[2]);
                }
                break;

            case AIIO_CI13162_CMD_WAKE:
                os_trace("[CI13162] wake cmd_id=%u\r\n", (unsigned int)message.data[0]);
                break;

            case AIIO_CI13162_CMD_RESET:
                os_trace("[CI13162] software reset\r\n");
                bl_sys_reset_por();
                break;

            default:
                break;
        }
    }
}

void aiio_ci13162_uart_poll(void)
{
    aiio_ci13162_process_version_query();
}

int32_t aiio_ci13162_uart_send_volume(uint8_t value)
{
    char request[40];
    int request_length;
    int sent_length;

    if ((value < 1U) ||
        (value > 7U) ||
        (s_aiio_ci13162_command_queue == NULL)) {
        return -1;
    }

    request_length = snprintf(request,
                              sizeof(request),
                              "{\"cmd\":8,\"data\":[%u]}\r\n",
                              (unsigned int)value);
    if ((request_length <= 0) || ((size_t)request_length >= sizeof(request))) {
        return -1;
    }

    sent_length = aiio_ci13162_uart_tx(request,
                                       (uint32_t)request_length);
    return (sent_length == request_length) ? 0 : -1;
}

int32_t aiio_ci13162_uart_query_volume(void)
{
    int sent_length;
    uint32_t query_length;

    if (s_aiio_ci13162_command_queue == NULL) {
        return -1;
    }

    query_length = (uint32_t)(sizeof(s_aiio_ci13162_volume_query) - 1U);
    sent_length = aiio_ci13162_uart_tx(s_aiio_ci13162_volume_query,
                                       query_length);
    return (sent_length == (int)query_length) ? 0 : -1;
}

int32_t aiio_ci13162_uart_send_mute(void)
{
    int sent_length;
    uint32_t request_length;

    if (s_aiio_ci13162_command_queue == NULL) {
        return -1;
    }

    request_length = (uint32_t)(sizeof(s_aiio_ci13162_volume_mute) - 1U);
    sent_length = aiio_ci13162_uart_tx(s_aiio_ci13162_volume_mute,
                                       request_length);
    return (sent_length == (int)request_length) ? 0 : -1;
}

void aiio_ci13162_uart_set_volume_callback(
    aiio_ci13162_volume_info_cb_t callback)
{
    s_aiio_ci13162_volume_info_cb = callback;
}

void aiio_ci13162_uart_set_audio_callback(aiio_ci13162_audio_cb_t callback)
{
    s_aiio_ci13162_audio_cb = callback;
}

int32_t aiio_ci13162_uart_send_audio_start(uint32_t size)
{
    char request[48];
    int request_length;
    int sent_length;

    if (s_aiio_ci13162_command_queue == NULL) {
        return -1;
    }

    request_length = snprintf(request,
                              sizeof(request),
                              "{\"cmd\":30,\"data\":[%u,%u,%u,%u]}\r\n",
                              (unsigned int)(size & 0xFFU),
                              (unsigned int)((size >> 8) & 0xFFU),
                              (unsigned int)((size >> 16) & 0xFFU),
                              (unsigned int)((size >> 24) & 0xFFU));
    if ((request_length <= 0) || ((size_t)request_length >= sizeof(request))) {
        return -1;
    }

    sent_length = aiio_ci13162_uart_tx(request, (uint32_t)request_length);
    return (sent_length == request_length) ? 0 : -1;
}

int32_t aiio_ci13162_uart_send_raw(const uint8_t *data, uint32_t length)
{
    int sent_length;

    if ((data == NULL) || (length == 0U) || (s_aiio_ci13162_tx_mutex == NULL)) {
        return -1;
    }

    (void)xSemaphoreTake(s_aiio_ci13162_tx_mutex, portMAX_DELAY);
    sent_length = hosal_uart_send(&s_aiio_ci13162_uart, data, length);
    (void)xSemaphoreGive(s_aiio_ci13162_tx_mutex);
    return (sent_length == (int)length) ? 0 : -1;
}

int32_t aiio_ci13162_uart_get_volume_state(uint8_t *level, uint8_t *muted)
{
    if ((level == NULL) || (muted == NULL) ||
        (s_aiio_ci13162_volume_valid == 0U)) {
        return -1;
    }

    *level = s_aiio_ci13162_volume;
    *muted = s_aiio_ci13162_volume_muted;
    return 0;
}

int32_t aiio_ci13162_uart_get_volume(uint8_t *level)
{
    if ((level == NULL) || (s_aiio_ci13162_volume_valid == 0U)) {
        return -1;
    }

    *level = s_aiio_ci13162_volume;
    return 0;
}

int32_t aiio_ci13162_uart_request_version(void)
{
    int sent_length;
    uint32_t query_length;

    if (s_aiio_ci13162_command_queue == NULL) {
        return -1;
    }

    query_length = (uint32_t)(sizeof(s_aiio_ci13162_version_query) - 1U);
    sent_length = aiio_ci13162_uart_tx(s_aiio_ci13162_version_query,
                                       query_length);
    return (sent_length == (int)query_length) ? 0 : -1;
}

uint32_t aiio_ci13162_uart_get_voice_version(void)
{
    return (s_aiio_ci13162_voice_version_valid != 0U)
               ? s_aiio_ci13162_voice_version
               : 0U;
}
