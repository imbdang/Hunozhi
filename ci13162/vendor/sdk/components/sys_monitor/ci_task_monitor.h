/**
 * @file ci_task_monitor.h
 * @brief  System monitoring components
 *
 * Responsible for monitoring and controlling every task added to the monitoring queue to prevent any abnormalities in the task.
 * Avoid losses caused by exceptions not being handled in a timely manner.
 *
 * @version 0.1
 * @date 2019-04-02
 *
 * @copyright Copyright (c) 2019  Chipintelli Technology Co., Ltd.
 *
 */

#include "FreeRTOS.h"
#include "task.h"
#include "event_groups.h"
#include "ci_iwdg.h"
#include "ci_scu.h"
#include "sdk_default_config.h"
#include "ci_log.h"
#include <math.h>

/**
 * @addtogroup sys_monitor
 * @{
 */

#ifdef __cplusplus
extern "C" {
#endif

void monitor_creat(void (*call_back)(void));
void join_monitor(uint8_t* id,uint32_t time_ms, TaskHandle_t handle);
void exit_monitor(uint8_t id);
void task_alive(uint8_t id);
void task_monitor(void *pvparameters);

#ifdef __cplusplus
}
#endif

/**
 * @}
 */
