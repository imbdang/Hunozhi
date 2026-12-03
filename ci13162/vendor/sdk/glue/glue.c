/**
 * @file system_msg_deal.c
 * @brief  System message processing task
 * @version V1.0.0
 * @date 2019.01.22
 *
 * @copyright Copyright (c) 2019  Chipintelli Technology Co., Ltd.
 *
 */
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include "glue.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "timers.h"
#include "semphr.h"
#include "message_buffer.h"
#include "ci_log.h"
#include "ci_assert.h"

#include "sdk_default_config.h"
#include "ci_iisdma.h"
#include "ci_iis.h"
#include "ci_lowpower.h"
#include "ci_core_misc.h"
#include "voice_module_uart_protocol.h"
#include "voice_module_uart_protocol_g1.h"
#include "prompt_player.h"
#include "product_semantic.h"
#include "m_volume.h"
#include "debugger.h"
#include "ci_nvdata_manage.h"
#include "asr_api.h"
#include "status_share.h"
#include "codec_manager.h"
#include "asr_process_callback_decoder.h"
#include "simple_mp3_player.h"
#include "board.h"

#include "main_task.h"   /* mailbox của main task thay cho message-buffer SDK */


/* System message processing task state */
typedef enum
{
    USERSTATE_WAIT_MSG = 0,    /* Waiting for message */
    SYS_STATE_WAKUP_TIMEOUT,   /* Message timeout */
}user_task_state_t;

/* System state structure */
struct sys_manage_type
{
    uint8_t user_msg_state;                 /* System message processing task state */
    sys_wakeup_state_t wakeup_state;        /* System state: 0 = not woken up, 1 = woken up */
    sys_asr_state_t asr_state;              /* ASR state: 0 = idle, 1 = busy */
    uint8_t volset;                         /* Volume setting */
    uint8_t mute_voice_count;               /* Ensures ASR enable/disable calls are paired */
}sys_manage_data;

/* Wakeup mutex */
SemaphoreHandle_t WakeupMutex = NULL;

/* Exit-wakeup timer */
xTimerHandle exit_wakeup_timer = NULL;
/* Flag to ignore exit-wakeup events: handles the race condition where an ASR result and
   an exit-wakeup timer fire simultaneously — in that case wakeup should not be exited */
static int8_t ignore_exit_wakeup = 0;

/* Flag to ignore ASR recognition messages */
static int8_t ignore_asr_msg = 0;


/**
 * @brief Callback for command word recognition result playback completion
 *
 * @param cmd_handle Command info handle
 */
void default_play_done_callback(cmd_handle_t cmd_handle)
{
}


/**
 * @brief Get the wakeup state object
 *
 * @return sys_wakeup_state_t
 */
sys_wakeup_state_t get_wakeup_state(void)
{
    return sys_manage_data.wakeup_state;
}


/**
 * @brief Get the asr state
 *
 * @return sys_asr_state_t ASR state
 */
sys_asr_state_t get_asr_state(void)
{
    return sys_manage_data.asr_state;
}


/**
 * @brief Set system state to wakeup
 *
 * @param exit_wakup_ms Time until next wakeup exit, in ms
 */
void set_state_enter_wakeup(uint32_t exit_wakup_ms)
{
    sys_manage_data.wakeup_state = SYS_STATE_WAKEUP;/*update wakeup state*/
    ciss_set(CI_SS_WAKING_UP_STATE,CI_SS_WAKEUPED);
    ciss_set(CI_SS_WAKING_UP_STATE_FOR_SSP,CI_SS_WAKEUPED);
    xTimerStop(exit_wakeup_timer,0);
    xTimerChangePeriod(exit_wakeup_timer,pdMS_TO_TICKS(exit_wakup_ms),0);/*or used a new timer*/
    xTimerStart(exit_wakeup_timer,0);
}


/**
 * @brief Update wakeup timeout to keep the system in wakeup state
 *
 */
void update_awake_time(void)
{
    if (sys_manage_data.wakeup_state == SYS_STATE_WAKEUP)
    {
        set_state_enter_wakeup(EXIT_WAKEUP_TIME);
    }
}


/**
 * @brief Set system state to exit wakeup
 *
 */
void set_state_exit_wakeup(void)
{
    xTimerStop(exit_wakeup_timer,0);
    sys_manage_data.wakeup_state = SYS_STATE_UNWAKEUP;
    ciss_set(CI_SS_WAKING_UP_STATE,CI_SS_NO_WAKEUP);
    ciss_set(CI_SS_WAKING_UP_STATE_FOR_SSP,CI_SS_NO_WAKEUP);
    ciss_set(CI_SS_CMD_STATE,CI_SS_CMD_IS_NULL);
    ciss_set(CI_SS_CMD_STATE_FOR_SSP,CI_SS_CMD_IS_NULL);
}


#if USE_LOWPOWER_OSC_FREQUENCY
/* Timer for exiting down-frequency mode and entering OSC clock mode */
xTimerHandle exit_down_freq_mode_timer = NULL;

/**
 * @brief Timer callback for exiting down-frequency mode and entering OSC clock mode
 *
 * @param xTimer Timer handle
 */
void exit_down_freq_mode_cb(TimerHandle_t xTimer)
{
    xTimerStop(exit_down_freq_mode_timer,0);

    xSemaphoreTake(WakeupMutex, portMAX_DELAY);

    /* TODO: Verify the correctness of this condition logic */
    if((SYS_STATE_UNWAKEUP == get_wakeup_state())&&(POWER_MODE_NORMAL == get_curr_power_mode()))
    {
        if(( 0 == asrtop_sys_isbusy())&&(AUDIO_PLAY_STATE_IDLE == get_audio_play_state()))
        {
            // cm_stop_codec(HOST_MIC_RECORD_CODEC_ID, CODEC_INPUT);
            // audio_pre_rslt_stop();
            asrtop_asr_system_pause();
            power_mode_switch(POWER_MODE_OSC_FREQUENCY);
            asrtop_asr_system_continue();
            // cm_start_codec(HOST_MIC_RECORD_CODEC_ID, CODEC_INPUT);
            // audio_pre_rslt_start();
        }
        else
        {
            xTimerStart(exit_down_freq_mode_timer,0);
        }
    }
    xSemaphoreGive(WakeupMutex);
}
#endif

#if USE_LOWPOWER_OSC_FREQUENCY
/**
 * @brief VAD start interrupt callback, called in the VAD start ISR.
 *          Frequency must be raised above down-frequency mode to ensure recognition runs correctly.
 */
void vad_start_irq_cb(void)
{
    /* If system is in OSC frequency mode, switch to normal mode on VAD start */
    if(POWER_MODE_OSC_FREQUENCY == get_curr_power_mode())
    {
        // cm_stop_codec(HOST_MIC_RECORD_CODEC_ID, CODEC_INPUT);
        // audio_pre_rslt_stop();
        power_mode_switch(POWER_MODE_NORMAL);
        // cm_start_codec(HOST_MIC_RECORD_CODEC_ID, CODEC_INPUT);
        // audio_pre_rslt_start();
        xTimerStartFromISR(exit_down_freq_mode_timer,0);
    }
}
#endif



/**
 * @brief Switch to the wakeup ASR model. Called by the sys msg task; other tasks must
 *          send a model-switch message to trigger this via the sys msg task.
 */
void change_asr_wakeup_word(void)
{
    xSemaphoreTake(WakeupMutex, portMAX_DELAY);

    /*set wakeup state*/
    set_state_exit_wakeup();


    xSemaphoreGive(WakeupMutex);

    #if ADAPTIVE_THRESHOLD
    // dynmic_confidence_en_cfg(0);
    #endif
    #if USE_SEPARATE_WAKEUP_EN
    cmd_info_change_cur_model_group(1);
    ignore_asr_msg++;

    sys_msg_t send_msg;
    send_msg.msg_type = SYS_MSG_TYPE_CMD_INFO;
    sys_msg_cmd_info_data_t *msg_data = (sys_msg_cmd_info_data_t *)send_msg.msg_data;
    msg_data->cmd_info_status = MSG_CMD_INFO_STATUS_ENABLE_PROCESS_ASR;
    send_sys_msg_inner(&send_msg, sizeof(send_msg), NULL);
    #endif

    #if (ASR_SKIP_FRAME_CONFIG == 1)
    //if (get_cur_lm_states() < CLOSE_SKIP_MAX_MODEL_SIZE)
    {
        asr_dynamic_skip_close();
    }
    #endif

    #if USE_LOWPOWER_OSC_FREQUENCY
    // OSC clock mode can generate VAD START but cannot recognize; must switch to normal mode inside the VAD START ISR
    // cm_stop_codec(HOST_MIC_RECORD_CODEC_ID, CODEC_INPUT);
    // audio_pre_rslt_stop();
    asrtop_asr_system_pause();

    power_mode_switch(POWER_MODE_OSC_FREQUENCY);

    asrtop_asr_system_continue();
    // cm_start_codec(HOST_MIC_RECORD_CODEC_ID, CODEC_INPUT);
    // audio_pre_rslt_start();
    #elif USE_LOWPOWER_DOWN_FREQUENCY
    // Down-frequency mode supports normal recognition; switch back to normal mode after entering wakeup
    // cm_stop_codec(HOST_MIC_RECORD_CODEC_ID, CODEC_INPUT);
    // audio_pre_rslt_stop();
    asrtop_asr_system_pause();
    power_mode_switch(POWER_MODE_DOWN_FREQUENCY);
    asrtop_asr_system_continue();
    // cm_start_codec(HOST_MIC_RECORD_CODEC_ID, CODEC_INPUT);
    // audio_pre_rslt_start();
    #endif
}


/**
 * @brief Switch to the normal command ASR model. Called by the sys msg task; other tasks must
 *          send a model-switch message to trigger this via the sys msg task.
 *
 */
void change_asr_normal_word(void)
{
    #if (ASR_SKIP_FRAME_CONFIG == 1)
    asr_dynamic_skip_open();
    #endif

    #if USE_SEPARATE_WAKEUP_EN
    cmd_info_change_cur_model_group(0);
    ignore_asr_msg++;

    sys_msg_t send_msg;
    send_msg.msg_type = SYS_MSG_TYPE_CMD_INFO;
    sys_msg_cmd_info_data_t *msg_data = (sys_msg_cmd_info_data_t *)send_msg.msg_data;
    msg_data->cmd_info_status = MSG_CMD_INFO_STATUS_ENABLE_PROCESS_ASR;
    send_sys_msg_inner(&send_msg, sizeof(send_msg), NULL);
    #endif

    #if ADAPTIVE_THRESHOLD
    // dynmic_confidence_en_cfg(1);
    // dynmic_confidence_config(-20, 10, 1);
    #endif
}


/**
 * @brief Playback-done callback for entering wakeup mode.
 *          In addition to unmuting, sends a model-switch message to switch to the normal command model.
 *
 * @param cmd_handle
 */
void play_enter_wakeup_done_cb(cmd_handle_t cmd_handle)
{
    sys_msg_t send_msg;
    send_msg.msg_type = SYS_MSG_TYPE_CMD_INFO;
    sys_msg_cmd_info_data_t *msg_data = (sys_msg_cmd_info_data_t *)send_msg.msg_data;
    msg_data->cmd_info_status = MSG_CMD_INFO_STATUS_POST_CHANGE_ASR_NORMAL_WORD;
    send_sys_msg_inner(&send_msg, sizeof(send_msg), NULL);

}


/**
 * @brief Playback-done callback for exiting wakeup mode.
 *          In addition to unmuting, sends a model-switch message to switch back to the wakeup model
 *          and updates system state.
 *
 * @param cmd_handle
 */
void play_exit_wakeup_done_cb(cmd_handle_t cmd_handle)
{
    sys_msg_t send_msg;
    send_msg.msg_type = SYS_MSG_TYPE_CMD_INFO;
    sys_msg_cmd_info_data_t *msg_data = (sys_msg_cmd_info_data_t *)send_msg.msg_data;
    msg_data->cmd_info_status = MSG_CMD_INFO_STATUS_POST_CHANGE_ASR_WAKEUP_WORD;
    send_sys_msg_inner(&send_msg, sizeof(send_msg), NULL);


    ci_loginfo(LOG_USER,"inactivate\n");
}


/**
 * @brief when exit wakup state, need deal some common thing, such as
 *        power mode set, change asr word, wakup state flag set, play wakeup prompt.
 *        asr_busy_check used for immediately exit or wait for current ASR deal done.
 *
 * @param asr_busy_check : 0:no need check asr busy, 1:need check asr busy
 */
void exit_wakeup_deal(uint32_t asr_busy_check)
{
    xSemaphoreTake(WakeupMutex, portMAX_DELAY);

    /*already in unwakeup state, so do nothing*/
    if(SYS_STATE_UNWAKEUP == get_wakeup_state())
    {
        xSemaphoreGive(WakeupMutex);
        return;
    }

    /*now asr busy,so need wait not busy, then call this function again*/
    if((1 == asr_busy_check)&&(SYS_STATE_ASR_BUSY == get_asr_state()))
    {
        sys_manage_data.user_msg_state = SYS_STATE_WAKUP_TIMEOUT;
        DBG_INFO("SYS", "sleep later, asr busy");
        xSemaphoreGive(WakeupMutex);
        return;
    }
    DBG_INFO("SYS", "sleep");
    #if PLAY_EXIT_WAKEUP_EN
    /*play exit wakeup voice*/
    prompt_play_by_cmd_string("<inactivate>", -1, play_exit_wakeup_done_cb,false);
    #else
    play_exit_wakeup_done_cb(0);
    #endif

    xSemaphoreGive(WakeupMutex);
}


/**
 * @brief when enter wakup state, need deal some common thing, such as
 *        power mode set, change asr word, wakup state flag set, play wakeup prompt
 *
 * @param exit_wakup_ms : wakeup state keep times,
 */
/* Voice glue_enter_wake() plays for this wake. */
static uint16_t s_wake_voice = 0;

static void glue_play_wake(play_done_callback_t done)
{
    prompt_play_by_voice_id(s_wake_voice, done, true);
}

void enter_wakeup_deal(uint32_t exit_wakup_ms, cmd_handle_t cmd_handle )
{
    xSemaphoreTake(WakeupMutex, portMAX_DELAY);
    DBG_INFO("SYS", "wakeup %s, %u ms", (SYS_STATE_UNWAKEUP == get_wakeup_state()) ? "on" : "again",
             (unsigned int)exit_wakup_ms);

    /*if last state is unwakeup, need change asr word*/
    if(SYS_STATE_UNWAKEUP == get_wakeup_state())
    {
        #if (USE_LOWPOWER_OSC_FREQUENCY||USE_LOWPOWER_DOWN_FREQUENCY)
        // cm_stop_codec(HOST_MIC_RECORD_CODEC_ID, CODEC_INPUT);
        // audio_pre_rslt_stop();
        asrtop_asr_system_pause();
        power_mode_switch(POWER_MODE_NORMAL);
        asrtop_asr_system_continue();
        // cm_start_codec(HOST_MIC_RECORD_CODEC_ID, CODEC_INPUT);
        // audio_pre_rslt_start();
        #endif
    }

    //if(cmd_handle != INVALID_HANDLE)
    #if (COMMAND_INFO_VER == 3)
    if (cmd_info_is_auto_play(cmd_handle))
    #endif
    {
        /*if last state is unwakeup, need change asr word*/
        if(SYS_STATE_UNWAKEUP == get_wakeup_state())
        {
#if PLAY_ENTER_WAKEUP_EN
            if (m_volume_is_muted())
            {
                play_enter_wakeup_done_cb(cmd_handle);
            }
            else
            {
                glue_play_wake(play_enter_wakeup_done_cb);
            }
            #else
            play_enter_wakeup_done_cb(cmd_handle);
            #endif
        }
        else
        {
#if PLAY_ENTER_WAKEUP_EN
            if (m_volume_is_muted())
            {
                default_play_done_callback(cmd_handle);
            }
            else
            {
                glue_play_wake(default_play_done_callback);
            }
            #else
            default_play_done_callback(cmd_handle);
            #endif
        }
    }

    /*set wakeup state,and update timer*/
    set_state_enter_wakeup(exit_wakup_ms);

    xSemaphoreGive(WakeupMutex);
}


/**
 * @brief : exit wakup timer callback function, this sample code will wait asr idle when exit wakeup,
 *          if you want immediately eixt wakeup, use exit_wakeup_deal(0)
 *
 * @param xTimer : timer handle
 */
void exit_wakeup_timer_callback(TimerHandle_t xTimer)
{
    (void)xTimer;
    /* Hết giờ wake -> bắn MAIN_SIG_TIMEOUT cho app FSM (chạy ở timer-service task). */
    (void)main_task_post(MAIN_SIG_TIMEOUT, 0);
}


/**
 * @brief Volume set function
 *
 * @param vol Volume value
 */
uint8_t vol_set(char vol)
{
    if(vol <= VOLUME_MAX && vol >= VOLUME_MIN && sys_manage_data.volset != vol)
    {
        sys_manage_data.volset = vol;
        audio_play_set_vol_gain(VOLUME_DAC_GAIN(vol));
        cinv_item_write(NVDATA_ID_VOLUME, sizeof(sys_manage_data.volset), &sys_manage_data.volset);
    }
    return sys_manage_data.volset;
}

uint8_t vol_get(void)
{
    return sys_manage_data.volset;
}


/**
 * @brief A simple code for other component send system message to this module, just wrap freertos queue function
 *
 * @param flag_from_isr : 0 call this function not from isr, other call this from isr
 * @param send_msg : system message
 * @param xHigherPriorityTaskWoken : if call this not from isr set NULL
 * @return BaseType_t
 */
/* Dịch sys_msg (hợp đồng SDK) -> event của app. Thay message-buffer cũ.
 * SYS_MSG_TYPE_ASR        -> MAIN_SIG_ASR_RESULT (kèm payload asr_data, app + glue_classify_asr)
 * SYS_MSG_TYPE_CMD_INFO   -> MAIN_SIG_CMD_INFO  (arg = status; glue_cmd_info xử lý)
 * SYS_MSG_TYPE_AUDIO_IN.. -> MAIN_SIG_BOOT
 * còn lại (KEY/COM/I2C)   -> bỏ qua (chưa dùng cho sản phẩm này). */
static BaseType_t glue_msg_to_event(void *msg_data, uint32_t msg_len, BaseType_t *woken)
{
    if (msg_data == NULL || msg_len > sizeof(sys_msg_t))
    {
        return pdFALSE;
    }
    sys_msg_t *m = (sys_msg_t *)msg_data;
    bool is_isr = (0 != check_curr_trap());

    switch (m->msg_type)
    {
    case SYS_MSG_TYPE_ASR:
        if (is_isr)
        {
            /* ASR thường tới từ task; ISR (hiếm) chỉ bắn cờ, mất payload là chấp nhận */
            (void)main_task_post_isr(MAIN_SIG_ASR_RESULT, 0, woken);
        }
        else
        {
            (void)main_task_post_data(MAIN_SIG_ASR_RESULT, 0, m->msg_data, sizeof(sys_msg_asr_data_t));
        }
        break;
    case SYS_MSG_TYPE_CMD_INFO:
    {
        uint8_t st = ((sys_msg_cmd_info_data_t *)m->msg_data)->cmd_info_status;
        if (is_isr) { (void)main_task_post_isr(MAIN_SIG_CMD_INFO, st, woken); }
        else        { (void)main_task_post(MAIN_SIG_CMD_INFO, st); }
        break;
    }
    case SYS_MSG_TYPE_AUDIO_IN_STARTED:
        (void)main_task_post(MAIN_SIG_BOOT, 0);
        break;
    default:
        break;
    }
    return pdTRUE;
}

BaseType_t send_msg_to_sys_task(void *msg_data, uint32_t msg_len, BaseType_t *xHigherPriorityTaskWoken)
{
    return glue_msg_to_event(msg_data, msg_len, xHigherPriorityTaskWoken);
}

/**
 * @brief Internal interface, do not use in application code
 */
BaseType_t send_sys_msg_inner(void *msg_data, uint32_t msg_len, BaseType_t *xHigherPriorityTaskWoken)
{
    return glue_msg_to_event(msg_data, msg_len, xHigherPriorityTaskWoken);
}

/**
 * @brief Handle model-switch requests
 *
 * @param cmd_info_msg
 */
void sys_deal_cmd_info_msg(sys_msg_cmd_info_data_t *cmd_info_msg)
{
    /**
     * This function handles requests to exit wakeup mode and switch ASR models. Requesters are
     * typically other threads. If model switching and playback are asynchronous, firmware info
     * fetched during playback may be lost, causing playback errors. Running both operations in
     * the sys_msg thread avoids this issue.
     * When reasoning about ignore_exit_wakeup, remember that playback is an asynchronous request —
     * between playback start and playback-done, new system state updates, model switches, or
     * low-power transitions may arrive.
     */
    if(MSG_CMD_INFO_STATUS_POST_CHANGE_ASR_WAKEUP_WORD == cmd_info_msg->cmd_info_status)
    {
        /**
         * Request to switch to the wakeup network. This message is sent after the exit-wakeup
         * prompt finishes playing. ignore_exit_wakeup is checked here because a re-wakeup may
         * occur during the exit-wakeup playback — in that case the model-switch message should
         * be discarded since system state has already been reset by the new recognition result.
         * After switching, the system enters low-power mode, meaning the switch itself runs under
         * normal (non-low-power) mode.
         */
        if(ignore_exit_wakeup == 0)
        {
            /*change asr wakeup word*/
            change_asr_wakeup_word();
        }
    }
    else if(MSG_CMD_INFO_STATUS_POST_CHANGE_ASR_NORMAL_WORD == cmd_info_msg->cmd_info_status)
    {
        /* Switch to the normal command word network. This request is sent after the wakeup prompt
           finishes playing; at this point the system is already in working mode (non-low-power),
           so switching the model here is safe. */
        /*change asr normal word*/
        change_asr_normal_word();
    }
    else if(MSG_CMD_INFO_STATUS_EXIT_WAKEUP == cmd_info_msg->cmd_info_status)
    {
        /**
         * Request initiated by a software timer. ignore_exit_wakeup must be checked because in an
         * edge case, an ASR result message and this exit-wakeup message may both be in the queue at
         * the same time. If the ASR message was processed first, system state has already been updated
         * and this message should be discarded — otherwise it could overwrite the wakeup state before
         * all wakeup actions have completed, causing errors. If this message is processed first, the
         * subsequent ASR message will refresh the state correctly.
         */
        if(ignore_exit_wakeup == 0)
        {
            exit_wakeup_deal(1);
        }
    }
    else if(MSG_CMD_INFO_STATUS_ENABLE_EXIT_WAKEUP == cmd_info_msg->cmd_info_status)
    {
        /**
         * Sent from the ASR message handling site. Once this message is received, normal exit-wakeup
         * messages can be accepted again, because the full system state update sequence has completed —
         * at this point allowing an exit-wakeup message to refresh the state and run the full exit
         * sequence is safe.
         */
        if(ignore_exit_wakeup > 0)
        {
            ignore_exit_wakeup--;
        }
        CI_ASSERT(ignore_exit_wakeup>=0,"ignore_exit_wakeup err\n");
    }
    else if (MSG_CMD_INFO_STATUS_ENABLE_PROCESS_ASR == cmd_info_msg->cmd_info_status)
    {
        if (ignore_asr_msg > 0)
        {
            ignore_asr_msg--;
        }
    }
}


/**
 * @brief Re-arm exit-wakeup handling after an ASR result while awake.
 *        Mirrors the cwsl_sample helper; called from glue_classify_asr().
 */
void sys_ignore_exit_msg_in_queue(void)
{
    if (SYS_STATE_WAKEUP == get_wakeup_state())
    {
        sys_msg_t send_msg;
        ignore_exit_wakeup++;
        send_msg.msg_type = SYS_MSG_TYPE_CMD_INFO;
        sys_msg_cmd_info_data_t *msg_data = (sys_msg_cmd_info_data_t *)send_msg.msg_data;
        msg_data->cmd_info_status = MSG_CMD_INFO_STATUS_ENABLE_EXIT_WAKEUP;
        send_sys_msg_inner(&send_msg, sizeof(send_msg), NULL);
    }
}




/* ====================================================================
 *  GLUE API — app FSM (application/app.c) gọi xuống.
 *  Bọc các side-effect SDK ở trên thành interface gọn cho FSM.
 * ==================================================================== */

/** Khởi tạo glue: event queue + mutex + timer + cờ trạng thái SDK (SSP). */
void glue_init(void)
{
    if (WakeupMutex == NULL)
    {
        WakeupMutex = xSemaphoreCreateMutex();
    }

    sys_manage_data.wakeup_state = SYS_STATE_UNWAKEUP;
    ciss_set(CI_SS_WAKING_UP_STATE, CI_SS_NO_WAKEUP);
    ciss_set(CI_SS_WAKING_UP_STATE_FOR_SSP, CI_SS_NO_WAKEUP);
    sys_manage_data.user_msg_state = USERSTATE_WAIT_MSG;
    sys_manage_data.mute_voice_count = 0;

    exit_wakeup_timer = xTimerCreate("exit_wakeup", pdMS_TO_TICKS(EXIT_WAKEUP_TIME),
                                     pdFALSE, (void *)0, exit_wakeup_timer_callback);
    if (NULL == exit_wakeup_timer)
    {
        ci_logerr(LOG_USER, "create exit_wakeup_timer error\n");
    }

    ciss_set(CI_SS_USER_TASK_START, CI_SS_USER_TASK_START_EN);
}

/** Boot: nạp volume từ NV, phát welcome. */
void glue_boot(void)
{
    m_volume_init();

#if (EXCEPTION_RST_SKIP_BOOT_PROMPT)
    if (RETURN_OK != scu_get_system_reset_state())
    {
        sys_msg_t send_msg;
        send_msg.msg_type = SYS_MSG_TYPE_CMD_INFO;
        sys_msg_cmd_info_data_t *md = (sys_msg_cmd_info_data_t *)send_msg.msg_data;
        md->cmd_info_status = MSG_CMD_INFO_STATUS_POST_CHANGE_ASR_WAKEUP_WORD;
        send_sys_msg_inner(&send_msg, sizeof(send_msg), NULL);
    }
    else
#endif
    {
#if PLAY_WELCOME_EN
        if (m_volume_is_muted())
        {
            play_exit_wakeup_done_cb(INVALID_HANDLE);
        }
        else
        {
            vTaskDelay(pdMS_TO_TICKS(300));
            if (strncmp(TOSTRING(CI_CHIP_TYPE), "1308", 4) == 0)
            {
                vTaskDelay(pdMS_TO_TICKS(1000));
            }
            prompt_play_by_cmd_string("<welcome>", -1, play_exit_wakeup_done_cb, true);
        }
#else
        play_exit_wakeup_done_cb(INVALID_HANDLE);
#endif
    }

}

/** Xử lý message CMD_INFO (đổi model / low-power / enable-exit...). */
void glue_cmd_info(uint8_t status)
{
    sys_msg_cmd_info_data_t d;
    d.cmd_info_status = (sys_msg_cmd_info_status_t)status;
    sys_deal_cmd_info_msg(&d);
    /* status: 0 exit wakeup, 1 enable exit, 2 enable ASR, 3 to wake model, 4 to command model */
    DBG_INFO("SYS", "info %u ign=%d/%d", (unsigned int)status, (int)ignore_asr_msg, (int)ignore_exit_wakeup);
}

/** Vào wake (prompt enter + timer + cờ SSP). */
void glue_enter_wake(cmd_handle_t cmd_handle, uint16_t voice_id)
{
    s_wake_voice = voice_id;
    enter_wakeup_deal(EXIT_WAKEUP_TIME, cmd_handle);
    s_wake_voice = 0;
}

/** Thoát wake ngay (prompt exit + cờ SSP). */
void glue_exit_wake(void)
{
    exit_wakeup_deal(0);
}

#if LOG_ENABLE
/** CMD_LOG: one state report, through the text log. */
void glue_log_state(uint8_t app_state, uint16_t post_drop)
{
    uint32_t asr_id = 0U;

    (void)cmd_info_get_cur_model_id(NULL, &asr_id, NULL);
    /* p: prompts holding the mic paused / a prompt is playing */
    DBG_INFO("STATE", "a=%u w=%u v=%u m=%u i=%d/%d p=%u/%u",
              (unsigned int)app_state, (unsigned int)get_wakeup_state(),
              (unsigned int)get_asr_state(),
              (unsigned int)asr_id, (int)ignore_asr_msg, (int)ignore_exit_wakeup,
              (unsigned int)prompt_pause_count(), (unsigned int)prompt_is_playing());
    /* The SDK 3.0 library no longer has the FE buffer fill counter
     * (max_fe_wr_range), so there is no fe= field. */
    DBG_INFO("STATE", "mu=%u mic=%u d=%u h=%u/%u",
              m_volume_is_muted() ? 1U : 0U, get_mute_voice_in_state() ? 1U : 0U,
              (unsigned int)post_drop, (unsigned int)(xPortGetFreeHeapSize() / 1024U),
              (unsigned int)(xPortGetMinimumEverFreeHeapSize() / 1024U));
}
#endif

/**
 * @brief Phân loại kết quả ASR -> event semantic cho FSM.
 * @param raw  con trỏ sys_msg_asr_data_t (từ MAIN_SIG_ASR_RESULT.data)
 * @param arg  out: MAIN_SIG_WAKE/MAIN_SIG_COMMAND -> cmd_handle
 * @return MAIN_SIG_WAKE / MAIN_SIG_COMMAND / MAIN_SIG_NONE
 */
uint8_t glue_classify_asr(const void *raw, uint32_t *arg)
{
    sys_msg_asr_data_t *asr_msg = (sys_msg_asr_data_t *)raw;
    cmd_handle_t cmd_handle;
    if (arg) *arg = 0;

#if LOG_ENABLE
    if ((ignore_asr_msg != 0) && (MSG_ASR_STATUS_GOOD_RESULT == asr_msg->asr_status))
    {
        DBG_DROP("ASR", "ign=%d", (int)ignore_asr_msg);
    }
#endif

    if ((MSG_ASR_STATUS_GOOD_RESULT == asr_msg->asr_status) && (ignore_asr_msg == 0))
    {
        cmd_handle = (cmd_handle_t)asr_msg->asr_cmd_handle;

        if (SYS_STATE_WAKEUP == get_wakeup_state())
        {
            sys_ignore_exit_msg_in_queue();
        }

        ciss_set(CI_SS_CMD_SCORE, asr_msg->asr_score);

        if (cmd_info_is_wakeup_word(cmd_handle))
        {
            ciss_set(CI_SS_CMD_STATE, CI_SS_CMD_IS_WAKEUP);
            ciss_set(CI_SS_CMD_STATE_FOR_SSP, CI_SS_CMD_IS_WAKEUP);
            if (arg) *arg = (uint32_t)cmd_handle;
            return MAIN_SIG_WAKE;
        }
        else if (SYS_STATE_WAKEUP == get_wakeup_state())
        {
            ciss_set(CI_SS_CMD_STATE, CI_SS_CMD_IS_NORMAL);
            ciss_set(CI_SS_CMD_STATE_FOR_SSP, CI_SS_CMD_IS_NORMAL);
            if (arg) *arg = (uint32_t)cmd_handle;
            return MAIN_SIG_COMMAND;
        }
    }
    else if ((MSG_ASR_STATUS_NO_RESULT == asr_msg->asr_status) ||
             (MSG_ASR_STATUS_VAD_END == asr_msg->asr_status))
    {
        sys_manage_data.asr_state = SYS_STATE_ASR_IDLE;
    }
    else if (MSG_ASR_STATUS_VAD_START == asr_msg->asr_status)
    {
        sys_manage_data.asr_state = SYS_STATE_ASR_BUSY;
    }
    return MAIN_SIG_NONE;
}


