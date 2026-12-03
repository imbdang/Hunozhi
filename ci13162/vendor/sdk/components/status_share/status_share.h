#ifndef __STATUS_SHARE_H__
#define __STATUS_SHARE_H__

#include "ci_log.h"

typedef unsigned long status_t;

#define STATUS_SHARE_MODULE

#define INVALID_STATUS (((status_t)0) - 1) //Invalid status value

#define LOG_STATUS_SHARE CI_LOG_WARN

typedef enum
{
    EM_STATUS_ID_START = 0, //Normal state starting ID, used internally by this module, please do not modify it.
    CI_SS_EXT_OSC_CLK,      //Crystal frequency
    CI_SS_SRC_CLK,          //System clock source frequency
    CI_SS_AHB_CLK,          //AHB bus clock frequency
    CI_SS_APB_CLK,          //APB bus clock frequency
    CI_SS_IPCORE_CLK,       //IPCORE clock frequency
    CI_SS_SYSTEMTICK_CLK,   //OS tick clock frequency
    CI_SS_FREQ_CLBT_FACTOR, //Frequency calibration coefficient
    CI_SS_VAD_STATE,        //VAD status: 1. VAD start; 2. No VAD start
    CI_SS_ASR_SYS_STATE,    //ASR system status: ci_ss_asr_sys_state_t represents
    CI_SS_WAKING_UP_STATE,  //Whether it is currently awake: 1. In the awake state; 2. In the non-awakened state
    CI_SS_CMD_STATE,        //Is the current command word a wake-up word or a command word: 1. Wake-up word; 2. Command word
    CI_SS_CMD_SCORE,                //The score of the current command word
    CI_SS_CMD_SCORE_CHA0,           //In the dual-channel command word state, channel 0 score
    CI_SS_CMD_SCORE_CHA1,           //In the dual-channel command word state, channel 1 score
    CI_SS_WAKING_UP_STATE_FOR_SSP,  //Whether it is currently awake: 1. In the awake state; 2. In the non-awakened state
    CI_SS_CMD_STATE_FOR_SSP,        //Is the current command word a wake-up word or a command word: 1. Wake-up word; 2. Command word
    CI_SS_PLAY_STATE,               //Broadcast status: 1. Not broadcast; 2. Broadcast (may be added, local broadcast or network broadcast, what format to play, etc.)
    CI_SS_FLASH_HOST_STATE,
    CI_SS_AST_STATE,
    CI_SS_ASR_WARNING,
    CI_SS_FLASH_BNPU_STATE,
    CI_SS_MIC_VOICE_STATUE, //The status of the voice input by MIC: 0, not started; 1, normal status; 2, mute status
    CI_SS_ALC_STATE,        //ALC on and off status: 0, off; 1, on
    CI_SS_CWSL_OUTPUT_FLAG,  //Whether CWSL has recognition result output: 0. No recognition result; 1. Recognition result has been output.
    CI_SS_INTERCEPT_ASR_OUT, //Whether to intercept ASR output: 0, do not intercept; 1, intercept
    CI_SS_CWSL_IN_REG,      //Whether self-learning is in learning state.
    CI_SS_PR_ADDR,          //A certain base address is used by CWSL
    CI_SS_CWSL_INIT_DONE,   //Self-learning initialization completed
    CI_SS_START_SLEEP_PROCESS,  //Flags whether exit wake processing has begun.
    CI_SS_USER_TASK_START, //Marks whether the USER_TASK task has been started.
    CI_SS_FORCE_VAD,          //Used for force VAD
    CI_SS_SET_VADFE_SATES,    //Sets the vadfe state: pause, resume, ...
    CI_SS_DNN_RUN_STATE,      //DNN running state
    /*System parameter settings*/
    //decoder parameter settings
    CI_SS_DECODER_MIN_ACTIVE,   //The default is 400. If the number of nodes is less than 8000, you can try to change it to 300. Do not change it at will.
    CI_SS_DECODER_BEAM,         //Default 9.5
	
    CI_SS_VOICE_START_PRINT,
	
	//Serial ASR usage
    CI_SS_AC_MODEL_ADDR,
    CI_SS_AC_MODEL_SIZE,

    CI_SS_LUT_ADDR,
    CI_SS_JD_ASR_RLT_GOOD,

    CI_SS_DECODING_IS_RUNNING,

    CI_SS_NPU_WAIT_DECODER_CLEAR,
    CI_SS_DECODER_WAIT_NPU_CLEAR,

    CI_SS_VAD_STATE_MARK_USE,

    CI_SS_ASR_NPU_WAITING_FLAG,

    CI_SS_NN_OUT_BUFFER_FLAG_P,
	
	// CI_SS_E2E_OUT_ADDR_P,
    CI_SS_CINN_SRAM_TEM_BUFFER,
    CI_SS_CINN_SRAM_TEM_BUFFER_SIZE,

    CI_SS_NN_SHARE_BUF_ADDR,

    CI_SS_NN_PRINT,

    //The following values are used to count the number of status IDs and are used internally by this module. Please do not modify them.
    EM_STATUS_NUM,
    
} status_id_t;

typedef enum
{
    CI_SS_VAD_IDLE = 0, //VAD status detected as non-human voice
    CI_SS_VAD_START,
    CI_SS_VAD_ON, //VAD status detected as human voice
    CI_SS_VAD_END
} ci_ss_vad_state_t;

typedef enum
{
    CI_SS_ALC_OFF = 0, //ALC is off
    CI_SS_ALC_UP,      //ALC is on
} ci_ss_alc_state_t;
typedef enum
{
    CI_SS_ASR_SYS_POWER_OFF = 0,    //ASR has not started yet
    CI_SS_ASR_SYS_STARTED_UP,       //ASR started
    CI_SS_ASR_SYS_IDLE,             //ASR system is in unidentified state (no VAD)
    CI_SS_ASR_SYS_BUSY,             //ASR system is in computing state
    CI_SS_ASR_SYS_PAUSE,            //ASR system is in PAUSE state
} ci_ss_asr_sys_state_t;

typedef enum
{
    CI_SS_USER_TASK_START_NOT = 1, //USER_TASK is not started
    CI_SS_USER_TASK_START_EN = 2,  //USER_TASK started
} ci_ss_user_task_start_t;

typedef enum
{
    CI_SS_NO_WAKEUP = 0, //The system is currently in a non-awakened state
    CI_SS_WAKEUPED,      //The system is currently in the wake-up phase
} ci_ss_wakeup_state_t;

typedef enum
{
    CI_SS_CMD_IS_NULL = 0,
    CI_SS_CMD_IS_WAKEUP, //The current command word is the wake word
    CI_SS_CMD_IS_NORMAL,     //The current command word is a non-wake word
} ci_ss_cmd_state_t;

typedef enum
{
    CI_SS_PLAY_STATE_IDLE = 0, //Not currently broadcast
    CI_SS_PLAY_STATE_PLAYING,  //Currently in broadcast status
} ci_ss_play_state;

typedef enum
{
    CI_SS_FLASH_POWER_OFF = 0,
    CI_SS_FLASH_IDLE,
    CI_SS_FLASH_READ,
    CI_SS_FLASH_WRITE,
    CI_SS_FLASH_ERASE,
    CI_SS_FLASH_READ_UNIQUE_ID,
} ci_ss_flash_state;

typedef enum
{
    CI_SS_MIC_VOICE_NOT_START = 0,
    CI_SS_MIC_VOICE_NORMAL,
    CI_SS_MIC_VOICE_MUTE,
} ci_ss_mic_voice_state;

/**
 * @brief Information sharing module initialization.
 */
void ciss_init(void);

/**
 * @brief Set the status information. If the status changes and it is a waitable state, send the status wait event flag.
 * 
 * @param id Status information identifier, specifying the status to be set.
 * @param value The status value to set.
 */
void ciss_set(status_id_t id, status_t value);

/**
 * @brief Read status information.
 * 
 * @param id Status information identifier, specifying the status to be read.
 * @return The status value to read.
 */
status_t ciss_get(status_id_t id);



#endif
