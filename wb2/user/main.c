#include <stdio.h>
#include <string.h>

#include "bl_sys.h"
#include "easyflash_common.h"
#include "blog.h"

#include <FreeRTOS.h>
#include <task.h>
#include <lwip/tcpip.h>

#include "app_config.h"
#include "hardware.h"
#include "button_task.h"
#include "msg_task.h"
#include "m_led_stt.h"
#include "m_database.h"
#include "m_wifi.h"
#include "m_mqtt.h"
#include "process_data.h"
#include "event_driven.h"
#include "task_list.h"
#include "audio_task.h"

#include <bl_wdt.h>
#include "aiio_ci13162_uart.h"
#include "flash_api.h"

/**
 * initialize some feature:
 * + gpio
 * + database
 * + ble
 * + wifi
 * + mqtt instances
 */

void main(void)
{
    aiio_ci13162_uart_hold_tx_idle();
    bl_sys_init(); // if use ble ,must init
#if DEBUG_ENABLE == 0
    bl_sys_logall_disable();
#else
    bl_sys_logall_enable();
#endif

    if (bl_wdt_init(AIIO_WDT_TIMEOUT_MS) != 0)
    {
        printf("Watchdog initialization failed\r\n");
    }

    easyflash_init();
    m_db_read_device_id();
    if (aiio_ci13162_uart_init() != 0)
    {
        printf("CI13162 UART initialization failed\r\n");
    }
    aiio_ci13162_power_init();

    tcpip_init(NULL, NULL);
    blog_set_level_log_component(BLOG_LEVEL_INFO, "hardware");

    /* before Wi-Fi and buttons: both post triggers to its queue */
    audio_task_init();

    /* have to init wifi and mqtt first. because database was built from them */
    m_wifi_init();
    m_mqtt_init();
    m_database_init();

    button_task_init();
    m_led_stt_init();

    msg_task_init();
    m_event_init();

    uint8_t reason_reset = flash_read_rs_reason();
    if (reason_reset)
    {
        last_reason_reset = reason_reset;
        flash_set_rs_reason(0);
    }

    /* start stack */
    task_list_create(TASK_ID_MAIN_LOOP);
    vTaskDelete(NULL);
}
