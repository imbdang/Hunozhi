/**
 * @file ci_system_info.h
 * @brief Get stack, task and other information interface
 * @version 1.0
 * @date 2019-02-21
 * 
 * @copyright Copyright (c) 2019 Chipintelli Technology Co., Ltd.
 * 
 */
#ifndef _CI_SYSTEM_INFO_H_
#define _CI_SYSTEM_INFO_H_

#include "ci_debug_config.h"
#include "sdk_default_config.h"
#ifdef __cplusplus
extern "C"
{
#endif

#if !SDK_RELEASE_EN
#define PRINT_MEM_STATUS()     get_mem_status()
#define PRINT_FMEM_STATUS()    get_fmem_status()
#define PRINT_TASK_STATUS()    get_task_status()
#else
#define PRINT_MEM_STATUS()     do{}while(0)
#define PRINT_FMEM_STATUS()    do{}while(0)
#define PRINT_TASK_STATUS()    do{}while(0)
#endif

/**
 * @ingroup assist
 * @defgroup system_info System status query
 * @brief System task and heap status query for debugging use
 * @{
 */
extern void get_mem_status(void);
extern void get_fmem_status(void);
extern void get_task_status(void);
//extern void get_task_runtime(void);

/** @} */

#ifdef __cplusplus
}
#endif

#endif /* _CI_SYSTEM_INFO_H_ */
