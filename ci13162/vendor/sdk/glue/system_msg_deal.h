/**
 * @file    system_msg_deal.h
 * @brief   Compatibility shim.
 *
 *          Several CI13LC SDK components hard-include "system_msg_deal.h" (the
 *          system message interface: sys_msg_t, SYS_MSG_TYPE_*, send_msg_to_sys_task,
 *          UserTaskManageProcess, ...). In this project that interface lives in the
 *          middleware module m_sys_msg.h. This shim keeps the SDK includes working
 *          without editing any SDK source.
 */
#ifndef _SYSTEM_MSG_DEAL_H_
#define _SYSTEM_MSG_DEAL_H_

#include "glue.h"

#endif /* _SYSTEM_MSG_DEAL_H_ */
