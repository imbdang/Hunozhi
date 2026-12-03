#include "main_utility.h"
#include "process.h"

#include "commands.h"
#include "debugger.h"

void main_version_cmd(const main_msg_t *msg)
{
    if (msg->len == 0U)
    {
        data_frame_send_value(CMD_VER, (uint32_t)FW_VERSION_NUMBER);
    }
    else
    {
        DBG_DROP("CMD", "%u bad data", (unsigned int)msg->arg);
    }
}
