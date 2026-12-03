/**
  ******************************************************************************
  * @file asr_process_callbak.h
  * @Version V1.0.1
  * @Date 2019-3-15
  * @Summary asr callback function, VAD related
  ******************************************************************************
  * @note
  *
  * Copyright belongs to chipintelli company and may not be used or modified without permission
  *
  ******************************************************************************
  */ 

#ifndef _ASR_PROCESS_CALLBACK_H_
#define _ASR_PROCESS_CALLBACK_H_


#ifdef __cplusplus
extern "C" {
#endif
  
#include "command_info.h"

#define MULTI_INTENTS_LAST_WORD_NUM     0xFF

typedef struct
{
    char* cmd_word;
    cmd_handle_t cmd_handle;
    unsigned int asrvoice_ptr;
    short confidence;
    short vocie_valid_frame_len;
    short voice_start_frame;
    short start_word_confidence;
    short end_word_confidence;
    short lowest_confidence;
    char cwsl_flag;
    #if (MULTI_INTENTS > 1)
    short frm;
    short sil_cfd;
    short path_node_cfd;
    #endif

}callback_asr_result_type_t;


/************************************
         ASR
*************************************/
typedef enum
{
    MSG_ASR_STATUS_GOOD_RESULT = 0x00,
    MSG_ASR_STATUS_NO_RESULT,    
    MSG_ASR_STATUS_VAD_START,    
    MSG_ASR_STATUS_AUDIO_PROCESS,    
    MSG_ASR_STATUS_VAD_END,    
    MSG_CWSL_STATUS_GOOD_RESULT,
}sys_msg_asr_status_t;


typedef struct
{
    sys_msg_asr_status_t asr_status;
    uint32_t asr_cmd_handle;
	uint32_t asr_pcm_base_addr;
    short asr_score;
    uint16_t asr_frames;
    uint8_t intent_num;
}sys_msg_asr_data_t;


int asr_result_callback(callback_asr_result_type_t * asr);


#ifdef __cplusplus
}
#endif


#endif

/***************** (C) COPYRIGHT Chipintelli Technology Co., Ltd. *****END OF FILE****/
