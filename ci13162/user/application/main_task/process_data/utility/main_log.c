#include "main_utility.h"
#include "process.h"

#include "commands.h"
#include "glue.h"
#include "debugger.h"

#if LOG_ENABLE
/* CMD_LOG: [] reads, [0] / [1] turns the log off / on. Replies [on]; while on,
 * the state report follows on the log wire (PA2). */
void main_log_cmd(const main_msg_t *msg)
{
    uint8_t on;

    if ((msg->len == 1U) && (msg->data[0] <= 1U))
    {
        debugger_set_on(msg->data[0] != 0U);
    }
    on = debugger_is_on() ? 1U : 0U;
    data_frame_send(CMD_LOG, &on, 1U);
    glue_log_state(main_task_state(), main_task_post_drops());
}
#endif
