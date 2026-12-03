#include "button_task.h"
#include "system_typedef.h"
#include "app_btn.h"
#include "hardware.h"

#include <stdint.h>

#include <FreeRTOS.h>
#include <task.h>

#include "m_led_stt.h"
#include "m_wifi.h"
#include "m_database.h"
#include "app_button.h"
#include "task_list.h"
#include "audio_task.h"

static const char *event_name[] = {"pressed", "release",
                                   "hold", "hold so long", "hold hong phim",
                                   "double click", "tripple click",
                                   "idle", "idle break", "invalid"};

extern void app_send_offline_message(uint8_t src);

/**
 * @brief VOICEBOX button handler: feed the state machine and run its action.
 * @param button_pin Button index (0 = volume up, 1 = function, 2 = volume down).
 * @param event      APP_BTN_EVT_* event.
 */
static void m_button_voicebox_event(int button_pin, int event)
{
    app_button_action_t action = app_button_voicebox_event((uint32_t)button_pin, event);

    switch (action)
    {
    case APP_BUTTON_ACTION_VOLUME_UP:
    case APP_BUTTON_ACTION_VOLUME_DOWN:
        /* Queue full or not ready: do nothing. */
        (void)app_button_post(action);
        break;
    case APP_BUTTON_ACTION_LED_SMART_CONFIG:
        m_led_stt_get_instance()._set_led_stt_smart_config_cb();
        break;
    case APP_BUTTON_ACTION_LED_AP_CONFIG:
        m_led_stt_get_instance()._set_led_stt_ap_config_cb();
        break;
    case APP_BUTTON_ACTION_SMART_CONFIG:
        app_send_offline_message(1);
        vTaskDelay(pdMS_TO_TICKS(100));

        m_db_get_instance()->_reset_db_without_sync_cb();
        m_wifi_get_instance().start_smart_config_cb();
        break;
    case APP_BUTTON_ACTION_AP_CONFIG:
        app_send_offline_message(1);
        vTaskDelay(pdMS_TO_TICKS(100));

        m_db_get_instance()->_reset_db_without_sync_cb();
        m_wifi_get_instance().start_ap_config_cb();
        break;
    case APP_BUTTON_ACTION_PLAY_AUDIO:
        audio_task_trigger(AUDIO_TRIGGER_BUTTON);
        break;
    default:
        break;
    }
}

static void on_button_event_cb(int button_pin, int event, void *data)
{
    os_trace("Button %d, event %s\r\n", button_pin, event_name[event]);

    m_button_voicebox_event(button_pin, event);
}

static void m_button_config(void)
{
    static app_btn_hw_config_t m_hw_button_initialize_value[BTN_VOICEBOX_COUNT];
    for (uint32_t i = 0; i < BTN_VOICEBOX_COUNT; i++)
    {
        m_hw_button_initialize_value[i].idle_level = BTN_VOICEBOX_IDLE_LEVEL;
        m_hw_button_initialize_value[i].last_state = BTN_VOICEBOX_IDLE_LEVEL;
        m_hw_button_initialize_value[i].pin = i;
    }

    app_btn_config_t conf;
    conf.config = &m_hw_button_initialize_value[0];
    conf.btn_count = BTN_VOICEBOX_COUNT;
    conf.get_tick_cb = sys_get_tick_ms;
    conf.btn_initialize = hw_button_config;
    conf.btn_read = hw_btn_read;

    app_btn_initialize(&conf);
    app_btn_register_callback(APP_BTN_EVT_PRESSED, on_button_event_cb, NULL);
    app_btn_register_callback(APP_BTN_EVT_RELEASED, on_button_event_cb, NULL);
    app_btn_register_callback(APP_BTN_EVT_HOLD, on_button_event_cb, NULL);
    app_btn_register_callback(APP_BTN_EVT_HOLD_SO_LONG, on_button_event_cb, NULL);
    app_btn_register_callback(APP_BTN_EVT_HOLD_HONG_PHIM, on_button_event_cb, NULL);
}

void button_scan_task(void *param)
{
    os_trace("button_scan_task\n");
    while (true)
    {
        app_btn_scan(NULL);

        vTaskDelay(pdMS_TO_TICKS(50));
    }
}

void button_task_init(void)
{
    m_button_config();

    os_trace("m_button_init\r\n");
    task_list_create(TASK_ID_BUTTON);
}
