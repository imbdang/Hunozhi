#include "main_task.h"
#include "process.h"
#include "main_utility.h"

#include "commands.h"
#include "response.h"
#include "m_volume.h"
#include "prompt_player.h"

/* ---------------- volume ---------------- */

static void cmd_volume_info(uint8_t result)
{
    uint8_t payload[3];

    payload[0] = m_volume_get();
    payload[1] = result;
    payload[2] = m_volume_is_muted() ? 1U : 0U;
    data_frame_send(CMD_VOLUME_INFO, payload, sizeof(payload));
}

void main_volume_cmd(const main_msg_t *msg)
{
    uint8_t value = (msg->len == 1U) ? msg->data[0] : 0xFFU;

    if ((uint8_t)msg->arg == CMD_VOLUME_GET)
    {
        cmd_volume_info((msg->len == 0U) ? VOLUME_RESULT_ACCEPTED : VOLUME_RESULT_REJECTED);
        return;
    }

    /* CMD_VOLUME: every request gets exactly one CMD_VOLUME_INFO. */
    if ((value >= M_VOLUME_MIN_LEVEL) && (value <= M_VOLUME_MAX_LEVEL))
    {
        uint8_t before = m_volume_get();

        (void)m_volume_set(value);
        cmd_volume_info(VOLUME_RESULT_ACCEPTED);
        if (m_volume_get() != before)
        {
            (void)prompt_play_by_voice_id(RESP_BEEP, NULL, true);
        }
    }
    else if (value == VOLUME_ACTION_MUTE)
    {
        m_volume_set_muted(true);
        cmd_volume_info(VOLUME_RESULT_ACCEPTED);
    }
    else if (value == VOLUME_ACTION_UNMUTE)
    {
        m_volume_set_muted(false);
        cmd_volume_info(VOLUME_RESULT_ACCEPTED);
    }
    else
    {
        cmd_volume_info(VOLUME_RESULT_REJECTED);
    }
}
