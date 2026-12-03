/**
 * @file task_list.h
 * @brief Table of the application tasks: id, name, entry, stack, priority.
 *
 * Each task is still created by its module's init function, at the same
 * point of the boot sequence as before, through task_list_create().
 * Middleware threads (database sync, HTTP server, Wi-Fi AP entry,
 * CI13162 UART RX) are created inside their own middleware module.
 */
#ifndef _TASK_LIST_H_
#define _TASK_LIST_H_

#include <stdint.h>

#include <FreeRTOS.h>
#include <task.h>

typedef enum
{
    TASK_ID_MAIN_LOOP = 0, /* event state machine, HTTP client, watchdog feed */
    TASK_ID_MSG,           /* BLE/MQTT message handler, CI13162 commands, volume */
    TASK_ID_BUTTON,        /* button scan */
    TASK_ID_AUDIO,         /* MP3 download over HTTP, feeds the CI13162 (cmd 30/31/32) */
    TASK_ID_MAX,
} app_task_id_t;

typedef struct
{
    app_task_id_t id;
    const char *name;
    TaskFunction_t entry;
    uint16_t stack_words;
    UBaseType_t priority;
} app_task_t;

/** @brief Create the task of one table row. */
void task_list_create(app_task_id_t id);

#endif /* _TASK_LIST_H_ */
