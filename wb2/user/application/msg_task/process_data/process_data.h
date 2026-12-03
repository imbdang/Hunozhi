#ifndef _APP_MQTT_H_
#define _APP_MQTT_H_

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "system_typedef.h"
#include "cJSON.h"

typedef void (*wswitch_message_handler_t)(cJSON *jsRoot);

typedef struct {
    wswitch_message_handler_t _handler;
    uint32_t                 _cmd_number;
} wswitch_handler_t;

/* reset reason from flash, reported in the startup message (100) */
extern uint8_t last_reason_reset;

void process_data_init(void);
void process_data_dispatch(cJSON *jsRoot);
void app_send_data(char *data, uint32_t length);

#endif /* _APP_MQTT_H_ */
