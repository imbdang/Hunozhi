/**
 * @file system_msg_deal.c
 * @brief  
 * @version V1.0.0
 * @date 2019.01.22
 * 
 * @copyright Copyright (c) 2019  Chipintelli Technology Co., Ltd.
 * 
 */

#pragma once

#ifndef _GLUE_H_
#define _GLUE_H_


#include <stdbool.h>
#include "FreeRTOS.h"
#include "task.h"
#include "command_info.h"


#ifdef __cplusplus
extern "C"
{
#endif



#define SYS_MAX_MSG_LEN       32



/************************************
         CMD_INFO
*************************************/
typedef enum
{
    MSG_CMD_INFO_STATUS_EXIT_WAKEUP = 0x00,
    MSG_CMD_INFO_STATUS_ENABLE_EXIT_WAKEUP,
    MSG_CMD_INFO_STATUS_ENABLE_PROCESS_ASR,
    MSG_CMD_INFO_STATUS_POST_CHANGE_ASR_WAKEUP_WORD,  
    MSG_CMD_INFO_STATUS_POST_CHANGE_ASR_NORMAL_WORD,  
}sys_msg_cmd_info_status_t;


typedef struct
{
    sys_msg_cmd_info_status_t cmd_info_status;
}sys_msg_cmd_info_data_t;

/************************************
         KEY
*************************************/
typedef enum
{
    MSG_KEY_STATUS_PRESS = 0x10,
    MSG_KEY_STATUS_PRESS_LONG,    
    MSG_KEY_STATUS_RELEASE,    
}sys_msg_key_status_t;


typedef struct
{
    sys_msg_key_status_t key_status;
    uint32_t key_index;
    uint32_t key_time_ms;           /*!< Time elapsed since the key was first pressed */
}sys_msg_key_data_t;

//! Macro definition, no key value
#define KEY_NULL                (0xff) 


/************************************
         MSG
*************************************/
#pragma pack(1)
typedef enum
{
    SYS_MSG_TYPE_ASR = 0,
    SYS_MSG_TYPE_CMD_INFO,
    SYS_MSG_TYPE_KEY,
    SYS_MSG_TYPE_COM,
    SYS_MSG_TYPE_AUDIO_IN_STARTED,
    SYS_MSG_TYPE_I2C,
}sys_msg_type_t;


typedef struct
{
    sys_msg_type_t msg_type;/*here will be modify use union*/
    uint8_t msg_data[SYS_MAX_MSG_LEN];
}sys_msg_t;
#pragma pack()

#if USE_TWO_MIC_DOA
#   define WAKEUP_CMD_COMING()             (get_wake_up_cmd_status()==1)
#   define SET_WAKEUP_CMD_STATUS(a)        set_wake_up_cmd_status(a)
#   define WAKEUP_WHEN_PLAYING()           wakeup_when_playing()
#   define SET_WAKEUP_WHEN_PLAYING_FLAG(a) set_wakeup_when_playing_flag(a)
#endif



typedef enum
{
    SYS_STATE_UNWAKEUP = 0,
    SYS_STATE_WAKEUP,
}sys_wakeup_state_t;

typedef enum
{
    SYS_STATE_ASR_IDLE = 0,
    SYS_STATE_ASR_BUSY,
    SYS_STATE_ASR_SUSPEND,
}sys_asr_state_t;

void exit_wakeup_deal(uint32_t asr_busy_check);
void enter_wakeup_deal(uint32_t exit_wakup_ms, cmd_handle_t cmd_handle);
sys_wakeup_state_t get_wakeup_state(void);
void update_awake_time(void);
BaseType_t send_msg_to_sys_task(void *msg_data, uint32_t msg_len, BaseType_t *xHigherPriorityTaskWoken);
BaseType_t send_sys_msg_inner(void *msg_data,uint32_t msg_len, BaseType_t *xHigherPriorityTaskWoken);

/* ---- GLUE API: app FSM (application/app.c) gọi xuống ---- */
void    glue_init(void);                          /* event queue + mutex + timer + cờ SSP */
void    glue_boot(void);                          /* volume/welcome/userapp/power-on hook  */
void    glue_cmd_info(uint8_t status);            /* xử lý CMD_INFO (đổi model/low-power)   */
void    glue_enter_wake(cmd_handle_t cmd_handle, uint16_t voice_id); /* vào wake: prompt voice_id + timer */
void    glue_exit_wake(void);                     /* thoát wake ngay (+ prompt <inactivate>) */
uint8_t glue_classify_asr(const void *raw, uint32_t *arg); /* ASR -> application event       */
void    glue_log_state(uint8_t app_state, uint16_t post_drop); /* CMD_LOG state report      */

/* Re-arm exit-wakeup handling after an ASR result while awake. */
void sys_ignore_exit_msg_in_queue(void);

bool get_mute_voice_in_state( void );

void default_play_done_callback(cmd_handle_t cmd_handle);
uint8_t vol_set(char vol);
uint8_t vol_get(void);
void pause_voice_in(void);
void resume_voice_in(void);

#ifdef __cplusplus
}
#endif
  
#endif


