#ifndef _MAIN_TASK_H_
#define _MAIN_TASK_H_

#include <stdbool.h>
#include <stdint.h>

#include "FreeRTOS.h"

#include "app_config.h"
#include "command_info.h"

typedef enum
{
    MAIN_SIG_NONE = 0,

    /* From the SDK glue */
    MAIN_SIG_BOOT,
    MAIN_SIG_ASR_RESULT,
    MAIN_SIG_CMD_INFO,
    MAIN_SIG_TIMEOUT,

    /* From uart_rx_task: one validated MCU frame */
    MAIN_SIG_MCU_COMMAND,

    /* From the audio stream (main_audio.c): arg = main_audio_event_t */
    MAIN_SIG_AUDIO,

    /* ASR result classified by glue_classify_asr() */
    MAIN_SIG_WAKE,
    MAIN_SIG_COMMAND,

    MAIN_SIG_MAX
} main_sig_t;

#define MAIN_MSG_DATA_LEN        32U
#define MAIN_TASK_MAILBOX_DEPTH  24U

typedef struct
{
    uint8_t sig;
    uint8_t len;
    uint32_t arg;
    uint8_t data[MAIN_MSG_DATA_LEN];
} main_msg_t;

void main_task(void *argument);

bool main_task_post(main_sig_t sig, uint32_t arg);
bool main_task_post_data(main_sig_t sig, uint32_t arg, const void *data, uint8_t len);
bool main_task_post_isr(main_sig_t sig, uint32_t arg, BaseType_t *woken);

/* UART RX task: one parsed MCU frame (process.c). */
bool main_task_post_mcu_command(uint8_t cmd, const uint8_t *data, uint8_t data_len);

/* Messages lost to a full mailbox, for CMD_LOG. */
uint16_t main_task_post_drops(void);

/* Global FSM (idle / serving): WAKE, COMMAND and TIMEOUT. Main task only. */
void main_fsm_dispatch(const main_msg_t *msg);

/* FSM state, for CMD_LOG: 0 idle, 1 serving. */
uint8_t main_task_state(void);

#endif /* _MAIN_TASK_H_ */
