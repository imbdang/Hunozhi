#include "app_button.h"

#include <stdbool.h>
#include <stdint.h>

#include <FreeRTOS.h>
#include <queue.h>

#include "app_btn.h"
#include "app_volume.h"

#define APP_BUTTON_COUNT 3U
#define APP_BUTTON_QUEUE_LEN 4U

typedef enum
{
    APP_BUTTON_HOLD_NONE = 0,
    APP_BUTTON_HOLD_HOLD,
    APP_BUTTON_HOLD_SO_LONG,
} app_button_hold_t;

static app_button_hold_t s_button_hold[APP_BUTTON_COUNT];
static QueueHandle_t s_button_queue = NULL;
static StaticQueue_t s_button_queue_buf;
static uint8_t s_button_queue_storage[APP_BUTTON_QUEUE_LEN * sizeof(uint8_t)];

static app_button_action_t app_button_function_event(int event)
{
    app_button_hold_t hold = s_button_hold[APP_BUTTON_INDEX_FUNCTION];

    switch (event)
    {
    case APP_BTN_EVT_HOLD:
        s_button_hold[APP_BUTTON_INDEX_FUNCTION] = APP_BUTTON_HOLD_HOLD;
        return APP_BUTTON_ACTION_LED_SMART_CONFIG;
    case APP_BTN_EVT_HOLD_SO_LONG:
        s_button_hold[APP_BUTTON_INDEX_FUNCTION] = APP_BUTTON_HOLD_SO_LONG;
        return APP_BUTTON_ACTION_LED_AP_CONFIG;
    case APP_BTN_EVT_RELEASED:
        s_button_hold[APP_BUTTON_INDEX_FUNCTION] = APP_BUTTON_HOLD_NONE;
        if (hold == APP_BUTTON_HOLD_HOLD)
        {
            return APP_BUTTON_ACTION_SMART_CONFIG;
        }
        if (hold == APP_BUTTON_HOLD_SO_LONG)
        {
            return APP_BUTTON_ACTION_AP_CONFIG;
        }
        /* short press: released before the hold time */
        return APP_BUTTON_ACTION_PLAY_AUDIO;
    default:
        return APP_BUTTON_ACTION_NONE;
    }
}

app_button_action_t app_button_voicebox_event(uint32_t index, int event)
{
    if (index == APP_BUTTON_INDEX_FUNCTION)
    {
        return app_button_function_event(event);
    }
    if (event != APP_BTN_EVT_PRESSED)
    {
        return APP_BUTTON_ACTION_NONE;
    }
    if (index == APP_BUTTON_INDEX_VOLUME_UP)
    {
        return APP_BUTTON_ACTION_VOLUME_UP;
    }
    if (index == APP_BUTTON_INDEX_VOLUME_DOWN)
    {
        return APP_BUTTON_ACTION_VOLUME_DOWN;
    }
    return APP_BUTTON_ACTION_NONE;
}

void app_button_init(void)
{
    s_button_queue = xQueueCreateStatic(APP_BUTTON_QUEUE_LEN,
                                        sizeof(uint8_t),
                                        s_button_queue_storage,
                                        &s_button_queue_buf);
}

bool app_button_post(app_button_action_t action)
{
    uint8_t item = (uint8_t)action;

    if ((action != APP_BUTTON_ACTION_VOLUME_UP) &&
        (action != APP_BUTTON_ACTION_VOLUME_DOWN))
    {
        return false;
    }
    if (s_button_queue == NULL)
    {
        return false;
    }
    return xQueueSend(s_button_queue, &item, 0) == pdTRUE;
}

void app_button_poll(void)
{
    uint8_t item;

    if (s_button_queue == NULL)
    {
        return;
    }
    while (xQueueReceive(s_button_queue, &item, 0) == pdTRUE)
    {
        switch ((app_button_action_t)item)
        {
        case APP_BUTTON_ACTION_VOLUME_UP:
            (void)app_volume_button_step(true);
            break;
        case APP_BUTTON_ACTION_VOLUME_DOWN:
            (void)app_volume_button_step(false);
            break;
        default:
            break;
        }
    }
}
