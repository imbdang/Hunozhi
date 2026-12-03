#ifndef _MAIN_UTILITY_H_
#define _MAIN_UTILITY_H_

#include <stdbool.h>
#include <stdint.h>

#include "main_task.h"

/* Small MCU command handlers and the volume logic. Main task only. */

/* ---- main_volume.c ---- */

/* CMD_VOLUME / CMD_VOLUME_GET from the MCU; always one CMD_VOLUME_INFO reply. */
void main_volume_cmd(const main_msg_t *msg);

/* ---- main_reset.c / main_version.c / main_log.c ---- */

void main_reset_cmd(const main_msg_t *msg);     /* CMD_RESET []: soft reset */
void main_version_cmd(const main_msg_t *msg);   /* CMD_VER []: reply FW_VERSION_NUMBER */
#if LOG_ENABLE
void main_log_cmd(const main_msg_t *msg);       /* CMD_LOG [] reads, [0]/[1] off/on */
#endif

#endif /* _MAIN_UTILITY_H_ */
