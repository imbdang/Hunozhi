#include "main_utility.h"

#include "ci_dpmu.h"
#include "debugger.h"

void main_reset_cmd(const main_msg_t *msg)
{
    if (msg->len == 0U)
    {
        dpmu_software_reset_system_config();
    }
    else
    {
        DBG_DROP("CMD", "%u bad data", (unsigned int)msg->arg);
    }
}
