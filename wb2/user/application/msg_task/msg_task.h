#ifndef _MSG_TASK_H_
#define _MSG_TASK_H_

#include "system_typedef.h"

/* create the message queue and start the message task */
void msg_task_init(void);

/* task entry, started by task_list_create(TASK_ID_MSG) */
void app_handler_msg_task(void *arg);

/* called by the MQTT and BLE receive paths */
void push_data_to_pqueue(m_data_t *message);

#endif /* _MSG_TASK_H_ */
