#include "task_list.h"

#include "main_task.h"
#include "msg_task.h"
#include "button_task.h"
#include "audio_task.h"

static const app_task_t task_list[TASK_ID_MAX] = {
    /*  id                 name               entry               stack     prio */
    {TASK_ID_MAIN_LOOP, "main_loop",       main_loop,          1024 * 3, 10},
    {TASK_ID_MSG,       "ble slave",       app_handler_msg_task, 1024 * 4, 15},
    {TASK_ID_BUTTON,    "led_button_task", button_scan_task,   1024 * 3, 4},
    {TASK_ID_AUDIO,     "audio_task",      audio_task,         1024 * 2, 12},
};

void task_list_create(app_task_id_t id)
{
    const app_task_t *task = &task_list[id];

    xTaskCreate(task->entry, task->name, task->stack_words, NULL, task->priority, NULL);
}
