#include "main_task.h"

#include <stdint.h>

#include <FreeRTOS.h>
#include <task.h>
#include <bl_wdt.h>

#include "event_driven.h"
#include "m_http_client.h"

void main_loop(void *param)
{
    const uint32_t delay_ms = 10;

    while (true)
    {
        m_event_loop(delay_ms);
        http_client_loop();

        bl_wdt_feed();

        vTaskDelay(pdMS_TO_TICKS(delay_ms));
    }
}
