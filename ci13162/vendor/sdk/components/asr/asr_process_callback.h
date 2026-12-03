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



void asr_flash_init(void);
void asr_process_init(void);
int set_pcm_vad_mark_flag(short *pcm_data,int frame_len);



#ifdef __cplusplus
}
#endif


#endif

/***************** (C) COPYRIGHT Chipintelli Technology Co., Ltd. *****END OF FILE****/
