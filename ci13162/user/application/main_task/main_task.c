#include <string.h>

#include "task_list.h"
#include "main_task.h"
#include "process.h"
#include "main_audio.h"

#include "commands.h"
#include "response.h"
#include "glue.h"
#include "debugger.h"


static uint16_t s_post_drop = 0;    /* messages lost to a full mailbox; CMD_LOG reports it */

/* ---------------- post: runs on the caller's task or ISR ---------------- */

static bool main_task_post_result(bool posted)
{
    if (!posted && (s_post_drop < UINT16_MAX))
    {
        s_post_drop++;
    }
    return posted;
}

bool main_task_post_data(main_sig_t sig, uint32_t arg, const void *data, uint8_t len)
{
    main_msg_t msg = {0};

    if ((len > MAIN_MSG_DATA_LEN) || ((data == NULL) && (len != 0U)))
    {
        return false;
    }

    msg.sig = (uint8_t)sig;
    msg.arg = arg;
    msg.len = len;
    if (len != 0U)
    {
        memcpy(msg.data, data, len);
    }
    return main_task_post_result(task_post(APP_TASK_MAIN_ID, &msg));
}

bool main_task_post(main_sig_t sig, uint32_t arg)
{
    return main_task_post_data(sig, arg, NULL, 0U);
}

bool main_task_post_isr(main_sig_t sig, uint32_t arg, BaseType_t *woken)
{
    main_msg_t msg = {0};

    msg.sig = (uint8_t)sig;
    msg.arg = arg;
    return main_task_post_result(task_post_isr(APP_TASK_MAIN_ID, &msg, woken));
}

bool main_task_post_mcu_command(uint8_t cmd, const uint8_t *data, uint8_t data_len)
{
    if (data_len > DATA_FRAME_MAX_DATA_LEN)
    {
        return false;
    }
    return main_task_post_data(MAIN_SIG_MCU_COMMAND, cmd, data, data_len);
}

uint16_t main_task_post_drops(void)
{
    return s_post_drop;
}

/* ---------------- inputs: runs on the main task ---------------- */

static void main_on_asr_result(const main_msg_t *msg)
{
    main_msg_t result = {0};
    uint32_t arg = 0;

    result.sig = glue_classify_asr(msg->data, &arg);
    result.arg = arg;
    if (result.sig != (uint8_t)MAIN_SIG_NONE)
    {
        main_fsm_dispatch(&result);
    }
}

typedef enum
{
    APP_ST_IDLE = 0,    /* only wake words may enter service mode */
    APP_ST_SERVING      /* wake accepted; other words are ignored */
} app_state_t;

static app_state_t s_state = APP_ST_IDLE;

#if DEBUGGER_ENABLE
static const char *const s_state_name[] = {"idle", "serving"};
#endif

/* Every state change goes through here, so the log shows where it got stuck. */
static void main_fsm_set(app_state_t next)
{
    if (next != s_state)
    {
        DBG_INFO("FSM", "%s -> %s", s_state_name[s_state], s_state_name[next]);
    }
    s_state = next;
}

/* ---------------- global FSM: runs on the main task ---------------- */

/* Tell the UART peer which wake word was heard, before the prompt starts. */
static void main_send_wake(cmd_handle_t handle)
{
    uint8_t wake_id = (uint8_t)cmd_info_get_command_id(handle);

    data_frame_send(CMD_WAKE, &wake_id, 1U);
}

void main_fsm_dispatch(const main_msg_t *msg)
{
    switch ((main_sig_t)msg->sig)
    {
    case MAIN_SIG_WAKE:
        DBG_INFO("FSM", "wake id=%u", (unsigned int)cmd_info_get_command_id((cmd_handle_t)msg->arg));
        main_send_wake((cmd_handle_t)msg->arg);
        glue_enter_wake((cmd_handle_t)msg->arg, RESP_WAKE_1);
        main_fsm_set(APP_ST_SERVING);
        break;
    case MAIN_SIG_COMMAND:
        DBG_DROP("FSM", "cmd id=%u, %s", (unsigned int)cmd_info_get_command_id((cmd_handle_t)msg->arg),
                 s_state_name[s_state]);
        break;
    case MAIN_SIG_TIMEOUT:
        if (s_state == APP_ST_SERVING)
        {
            DBG_INFO("FSM", "timeout");
            glue_exit_wake();
            main_fsm_set(APP_ST_IDLE);
        }
        break;
    default:
        break;
    }
}

uint8_t main_task_state(void)
{
    return (uint8_t)s_state;
}

// Case state machine of the main task
void main_task(void *argument)
{
    main_msg_t msg;

    (void)argument;

    while (1)
    {
        if (!task_receive(APP_TASK_MAIN_ID, &msg, UINT32_MAX))
        {
            continue;
        }

        switch ((main_sig_t)msg.sig)
        {
        // Once, audio input is up: volume, boot prompt
        case MAIN_SIG_BOOT:
            glue_boot();
            break;
        // SDK housekeeping, arg = status: switch to the wake/command model
        // after its prompt, clear the ignore_asr_msg / ignore_exit_wakeup counters
        case MAIN_SIG_CMD_INFO:
            glue_cmd_info((uint8_t)msg.arg);
            break;
        // One utterance decoded: classify into WAKE / COMMAND for the FSM
        case MAIN_SIG_ASR_RESULT:
            main_on_asr_result(&msg);
            break;
        // One frame from the Wi-Fi MCU: run its handler from the process.c table
        case MAIN_SIG_MCU_COMMAND:
            process_mcu_command(&msg);
            break;
        // Audio stream: a chunk arrived, the player took data or finished
        case MAIN_SIG_AUDIO:
            main_audio_event(&msg);
            break;
        // Everything else depends on the app state: TIMEOUT
        default:
            main_fsm_dispatch(&msg);
            break;
        }
    }
}
