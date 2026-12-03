#include "audio_task.h"

#include <stdbool.h>
#include <stdint.h>

#include <FreeRTOS.h>
#include <queue.h>
#include <task.h>

#include "app_config.h"
#include "system_typedef.h"
#include "aiio_ci13162_uart.h"
#include "m_http_client.h"
#include "task_list.h"

#define AUDIO_QUEUE_LEN 8U

typedef enum
{
    AUDIO_EVT_TRIGGER = 0, /* value: audio_trigger_t */
    AUDIO_EVT_REQ,         /* value: number of bytes wanted */
    AUDIO_EVT_END,
} audio_evt_type_t;

typedef struct
{
    uint8_t type;
    uint16_t value;
} audio_evt_t;

static const char *const s_trigger_name[] = {"got IP", "button"};

static QueueHandle_t s_audio_queue = NULL;
static StaticQueue_t s_audio_queue_buf;
static uint8_t s_audio_queue_storage[AUDIO_QUEUE_LEN * sizeof(audio_evt_t)];

/* Owned by the audio task only. Active from START until END. */
static uint8_t *s_audio_file = NULL;
static uint32_t s_audio_size;
static uint32_t s_audio_pos;
static bool s_audio_active;

static void audio_post(uint8_t type, uint16_t value)
{
    audio_evt_t evt = {type, value};

    if (xQueueSend(s_audio_queue, &evt, 0) != pdTRUE)
    {
        os_trace("[AUDIO] queue full, event %u lost\r\n", (unsigned int)type);
    }
}

/* CI13162 UART RX task context: hand REQ/END to the audio task at once. */
static void audio_on_ci13162(uint8_t command, uint16_t length)
{
    audio_post((command == AIIO_CI13162_AUDIO_REQ) ? AUDIO_EVT_REQ : AUDIO_EVT_END, length);
}

/* Download the file and send START. Stay idle if the download fails. */
static void audio_start(audio_trigger_t source)
{
    int32_t ret;

    os_trace("[AUDIO] trigger: %s\r\n", s_trigger_name[source]);
    if (s_audio_active)
    {
        os_trace("[AUDIO] playback active, trigger ignored\r\n");
        return;
    }

    os_trace("[AUDIO] download start http://%s:%s%s\r\n", AUDIO_SERVER, AUDIO_PORT, AUDIO_PATH);
    s_audio_file = http_get_file(AUDIO_SERVER, AUDIO_PORT, AUDIO_PATH,
                                 AUDIO_FILE_MAX_SIZE, &s_audio_size);
    if (s_audio_file == NULL)
    {
        os_trace("[AUDIO] download failed, idle\r\n");
        return;
    }
    os_trace("[AUDIO] downloaded %lu bytes\r\n", (unsigned long)s_audio_size);

    s_audio_pos = 0;
    s_audio_active = true;
    ret = aiio_ci13162_uart_send_audio_start(s_audio_size);
    os_trace("[AUDIO] START sent size=%lu ret=%ld\r\n", (unsigned long)s_audio_size, (long)ret);
}

/* Reply to REQ: the next length bytes, raw. Log after sending to keep the reply prompt. */
static void audio_send_chunk(uint16_t length)
{
    int32_t ret;

    ret = aiio_ci13162_uart_send_raw(s_audio_file + s_audio_pos, length);
    s_audio_pos += length;
    os_trace("[AUDIO] REQ n=%u total=%lu/%lu ret=%ld\r\n", (unsigned int)length,
             (unsigned long)s_audio_pos, (unsigned long)s_audio_size, (long)ret);
}

static void audio_end(void)
{
    vPortFree(s_audio_file);
    s_audio_file = NULL;
    s_audio_active = false;
    os_trace("[AUDIO] END received at %lu/%lu bytes, buffer freed, idle\r\n",
             (unsigned long)s_audio_pos, (unsigned long)s_audio_size);
}

void audio_task(void *param)
{
    audio_evt_t evt;

    while (1)
    {
        if (xQueueReceive(s_audio_queue, &evt, portMAX_DELAY) != pdTRUE)
        {
            continue;
        }
        switch (evt.type)
        {
        case AUDIO_EVT_TRIGGER:
            audio_start((audio_trigger_t)evt.value);
            break;
        case AUDIO_EVT_REQ:
            audio_send_chunk(evt.value);
            break;
        case AUDIO_EVT_END:
            audio_end();
            break;
        default:
            break;
        }
    }
}

void audio_task_trigger(audio_trigger_t source)
{
    static bool s_got_ip_seen = false;

    if (source == AUDIO_TRIGGER_GOT_IP)
    {
        if (s_got_ip_seen)
        {
            return;
        }
        s_got_ip_seen = true;
    }
    audio_post(AUDIO_EVT_TRIGGER, (uint16_t)source);
}

void audio_task_init(void)
{
    s_audio_queue = xQueueCreateStatic(AUDIO_QUEUE_LEN,
                                       sizeof(audio_evt_t),
                                       s_audio_queue_storage,
                                       &s_audio_queue_buf);
    aiio_ci13162_uart_set_audio_callback(audio_on_ci13162);
    task_list_create(TASK_ID_AUDIO);
}
