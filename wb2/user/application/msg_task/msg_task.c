#include "msg_task.h"

#include <string.h>

#include <FreeRTOS.h>
#include <task.h>
#include <queue.h>

#include "cJSON.h"
#include "aes_cbc128.h"
#include "aiio_ci13162_uart.h"
#include "m_mqtt.h"
#include "process_data.h"
#include "app_volume.h"
#include "app_button.h"
#include "task_list.h"

extern char key[16], iv[16];

QueueHandle_t pqueue;

static bool pdata_queue_init(void)
{
    if (pqueue == NULL)
    {
        pqueue = xQueueCreate(MAXIMUM_QUEUE_ITEM, sizeof(m_data_t));
        if (pqueue == NULL)
        {
            os_trace("%s fail\r\n", __func__);
            exit(-1);
        }
    }

    return true;
}

void push_data_to_pqueue(m_data_t *message)
{
    if (xQueueSend(pqueue, message, pdMS_TO_TICKS(0)) != pdPASS)
    {
        os_trace("Push to queue data rx fail\r\n");
    }
}

extern void ble_loop(void);
extern void ble_init_first(void);

void app_handler_msg_task(void *arg)
{
    m_data_t message_rcv_mqtt;
    m_ble_data_t msg_ble;
    memset(&msg_ble, 0, sizeof(msg_ble));
    uint32_t raw_len = 0;
    char raw_data[MAXIMUM_SIZE_MESSAGE];
    cJSON *jsRoot = NULL;
    ble_init_first();

    while (1)
    {
        aiio_ci13162_uart_process();
        app_volume_poll();
        app_button_poll();

        if (xQueueReceive(pqueue, &message_rcv_mqtt, 0) == pdPASS)
        {
            /* decode data */
            memset(raw_data, 0, sizeof(raw_data));
            aes_cbc128_init((uint8_t *)key, (uint8_t *)iv);
            if (aes_cbc128_decrypt((uint8_t *)message_rcv_mqtt.data, message_rcv_mqtt.length, (uint8_t *)raw_data, (size_t *)&raw_len) != AES_SUCCESS)
            {
                os_trace("Can not decrypt message\r\n");
                continue;
            }
            if (raw_len < 450)
            {
                printf("\r\ndecoded[%lu]: %s\r\n", raw_len, raw_data);
            }

            /* find handler of data */
            jsRoot = cJSON_Parse(raw_data);
            if (!jsRoot)
            {
                os_trace("Parse Json Fail\r\n");
                continue;
            }

            process_data_dispatch(jsRoot);

            cJSON_Delete(jsRoot);
        }
        else
        {
            ble_loop();
            m_mqtt_get_instance()._mqtt_loop();
        }

        aiio_ci13162_uart_poll();
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}

extern bool ble_init_queue(void);
void msg_task_init(void)
{
    app_volume_init();
    app_button_init();
    pdata_queue_init();
    ble_init_queue();
    process_data_init();

    task_list_create(TASK_ID_MSG);
}
