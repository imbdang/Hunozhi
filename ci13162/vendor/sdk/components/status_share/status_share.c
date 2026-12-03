/**
 * @file status_share.c
 * @brief Sample program
 * @version 1.0.0
 * @date 2021-12-16
 *
 * @copyright Copyright (c) 2021  Chipintelli Technology Co., Ltd.
 *
 */

#include <stdio.h>
#include "FreeRTOS.h"
#include "semphr.h" 
#include "event_groups.h"
#include "status_share.h"



#ifdef STATUS_SHARE_MODULE
volatile static status_t __attribute__((__section__(".share_mem"))) status_list[EM_STATUS_NUM] = {0};
#endif


/**
 * @brief Information sharing module initialization.
 */
void ciss_init(void)
{
    //void other_func_rpmsg_init(void);
    //other_func_rpmsg_init();
    ci_loginfo(LOG_STATUS_SHARE, "status_list addr = %08x\n",(uint32_t)status_list);
}

/**
 * @brief Read status information.
 * 
 * @param id Status information identifier, specifying the status to be read.
 * @return The status value to read.
 */
status_t ciss_get(status_id_t id)
{
    if (id < EM_STATUS_NUM)
    {
        return status_list[id];
    }
    else
    {
        return INVALID_STATUS;
    }
}

/**
 * @brief Set the status information. If the status changes and it is a waitable state, send the status wait event flag.
 * 
 * @param id Status information identifier, specifying the status to be set.
 * @param value The status value to set.
 */
void ciss_set(status_id_t id, status_t value)
{
    if (id < EM_STATUS_NUM)
    {
        if (status_list[id] != value)
        {
            status_list[id] = value;
        }
    }
}




