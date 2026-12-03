#include <stddef.h>

#include "process.h"

#include "main_utility.h"
#include "main_audio.h"

#include "commands.h"
#include "debugger.h"

typedef struct
{
    uint8_t cmd;
    void (*handler)(const main_msg_t *msg);
} process_handler_t;

/* ---------------- command table ---------------- */

static const process_handler_t s_handlers[] =
{
    {CMD_RESET,         main_reset_cmd},
    {CMD_VER,           main_version_cmd},
    {CMD_VOLUME,        main_volume_cmd},
    {CMD_VOLUME_GET,    main_volume_cmd},
    {CMD_AUDIO_START,   main_audio_start_cmd},
#if LOG_ENABLE
    {CMD_LOG,           main_log_cmd},
#endif
};

/* ---------------- UART RX task ---------------- */

void process_on_line(const char *line, uint16_t len)
{
    uint8_t data[DATA_FRAME_MAX_DATA_LEN];
    uint8_t cmd;
    uint8_t count;

    (void)len;
    if (!data_frame_parse(line, &cmd, data, &count))
    {
        DBG_DROP("DATA", "not a frame");
        return;
    }
    if (!main_task_post_mcu_command(cmd, data, count))
    {
        DBG_DROP("DATA", "cmd %u, main mailbox full", (unsigned int)cmd);
    }
}

/* ---------------- main task: route one MCU command ---------------- */

void process_mcu_command(const main_msg_t *msg)
{
    size_t i;

    for (i = 0; i < (sizeof(s_handlers) / sizeof(s_handlers[0])); i++)
    {
        if (s_handlers[i].cmd == (uint8_t)msg->arg)
        {
            DBG_INFO("CMD", "%u len %u", (unsigned int)msg->arg, (unsigned int)msg->len);
            s_handlers[i].handler(msg);
            return;
        }
    }
    DBG_DROP("CMD", "%u unknown", (unsigned int)msg->arg);
}
