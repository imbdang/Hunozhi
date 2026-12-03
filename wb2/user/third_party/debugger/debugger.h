#ifndef _DEBUGGER_H_
#define _DEBUGGER_H_

#include <stdio.h>

#include "app_config.h"

/* Log on the SDK console (UART0 TX GPIO16). DEBUG_ENABLE 0 drops every call. */
#define os_trace           \
    if (DEBUG_ENABLE == 1) \
    printf

#endif /* _DEBUGGER_H_ */
