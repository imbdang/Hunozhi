/**
  ******************************************************************************
  * @file asr_process_callbak.c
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
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include <stdio.h> 
#include "sdk_default_config.h"
#include "ci_log_config.h"
#include "asr_process_callback.h"
#include "FreeRTOS.h" 
#include "task.h"
#include "semphr.h"
#include "sdk_default_config.h"
#include "ci_flash_data_info.h"
#include "flash_rw_process.h"
#include "system_msg_deal.h"
#include "ci_log.h"
#include "status_share.h"
#include "alg_preprocess.h"
#include "m_asr.h"
#include "flash_rw_process.h"
#if USE_CWSL 
#include "cwsl_manage.h"
#endif

#define VAD_PCM_MARK_EN (1)

_XIF_ void asr_flash_init(void)
{
    flash_ctl_init();
    ci_flash_data_info_init(DEFAULT_MODEL_GROUP_ID);
}

_XIF_ void asr_process_init(void)
{
    extern void ci_set_fe_is_reduce_mem(int is_8bit);
    #if ASR_FE_REDUCE_MEM
    ci_set_fe_is_reduce_mem(1);
    #else
    ci_set_fe_is_reduce_mem(1);
    #endif
    
    uint32_t lg_model_addr;
    uint32_t lg_model_size;
    uint32_t ac_model_addr;
    uint32_t ac_model_size;
    get_current_model_addr(&ac_model_addr, &ac_model_size, &lg_model_addr, &lg_model_size);
    
    char model_type[8] = {0};
    post_read_flash(model_type,ac_model_addr,4);
   
    bool use_ulxx_type = false;
    if(!strncmp(model_type, "MOD6", 4))
    {
        use_ulxx_type = true;
    }

    #if USE_CWSL
    cwsl_set_vad_alc_config(1);
    cwsl_init();
    #endif

    extern void asr_vad_decode_init(bool use_ulxx_type);
    asr_vad_decode_init(use_ulxx_type);

    // for(int i  =0;i < 5;i++)
	// {	
	// 	void* addr = NULL;
	// 	uint32_t size = 0;
	// 	get_dnn_addr_by_id((uint16_t)i, &addr, &size);
	// 	if(addr)
	// 	{
	// 		addr = (void*)((int8_t*)addr + FLASH_CPU_READ_BASE_ADDR);
    //         asrtop_asr_system_create_model(lg_model_addr, lg_model_size,addr,size,NULL);
	// 	}
	// }
 
    /* No public prototype in SDK 3.0 (asr_api.h dropped it); same one as command_info_v2.c. */
    extern int asrtop_asr_system_create_model(unsigned int lg_model_addr,unsigned int lg_model_size,
        unsigned int ac_model_addr,unsigned int ac_model_size,void* pdata);
    asrtop_asr_system_create_model(FLASH_CPU_READ_BASE_ADDR + lg_model_addr, lg_model_size,FLASH_CPU_READ_BASE_ADDR + ac_model_addr,ac_model_size,NULL);

    /* Voice input tasks */
    extern void audio_in_preprocess_mode_task(void* p);
 
    xTaskCreate(audio_in_preprocess_mode_task,"audio_in_preprocess",400,NULL,4,NULL);

    //Print intermediate results
    extern int ctr_asr_detail_result(int p);
    #if ASR_MIDDLE_RESULT_OUT_EN
    ctr_asr_detail_result(1);
    #endif

    extern void config_adpt_cnt(int enable);
    config_adpt_cnt(ADAPTIVE_CNT_ENABLE);

    extern void config_max_stop_cfd(int enable,int nocnt_max_stop_cfd,int cnt_max_stop_cfd);
    config_max_stop_cfd(MAX_STOP_CFD_ENABLE,MAX_STOP_CFD_NOCNT,MAX_STOP_CFD_CNT);

    extern void config_max_vad_end_frm(int max_vad_end_frm);
    config_max_vad_end_frm(MAX_STOP_VAD_FRM);

    extern int config_base_confidence_count(short base_confidence,unsigned char valid_count);
    config_base_confidence_count(DEFAULT_CONFIDENCE,DEFAULT_CNT);

    extern void config_recover_result(int enable,int mode,int max_frm);
    config_recover_result(RECOVER_RESULT_ENABLE,RECOVER_RESULT_MODE,RECOVER_RESULT_MAX_FRM);
    
    extern void config_silprob_cnt(float base_silprob,int base_silcnt );
    config_silprob_cnt(DEFAULT_STOP_SILPROB,DEFAULT_STOP_SILCNT);

    extern int vad_rollback_fast_frm_cfg(int frames,bool enable);
    extern int vad_rollback_frm_cfg(int frames);
    vad_rollback_frm_cfg(VAD_START_BACK_FRAMES);
    vad_rollback_fast_frm_cfg(VAD_START_BACK_FRAMES_FASTER,VAD_START_BACK_FRAMES_ADAPTIVE_EN);
}


_XIF_ int set_pcm_vad_mark_flag(short *pcm_data,int frame_len)
{
    #if VAD_PCM_MARK_EN
    static int vad_start_marked = 0;//vad counts three frames, here to avoid repeatedly outputting the label three times
    static int vad_end_marked = 0;
    
    status_t vad_state = ciss_get(CI_SS_VAD_STATE_MARK_USE);//asr_vad gets vad_start time

    if((CI_SS_VAD_START == vad_state)&&(0 == vad_start_marked))
    {
        vad_start_marked = 1;
    	for(int i = 0;i < frame_len;i++)
        {
            pcm_data[i] = 30000;        
        }
        // ci_logdebug(LOG_ASR, "set vad start flag\n");
        vad_end_marked = 0;
        ciss_set(CI_SS_VAD_STATE_MARK_USE,CI_SS_VAD_ON);
    }
    
    if((CI_SS_VAD_END == vad_state)&&(0 == vad_end_marked))
    {
        vad_end_marked = 1;
        
    	for(int i = 0;i < frame_len;i++)
        {
            pcm_data[i] = -30000;        
        }
        vad_start_marked = 0;
        // ci_logdebug(LOG_ASR, "set vad end flag\n");
        ciss_set(CI_SS_VAD_STATE_MARK_USE,CI_SS_VAD_IDLE);
    }
    #endif

    return 0;
}


//After the voice processing is completed, the callback function for one frame must be as short as possible.
void audio_deal_one_frm_callback(void* para)
{
    /* data[0]: this frame's PCM, AUDIO_CAP_POINT_NUM_PER_FRM samples. Debug
     * log only: length and level of the voice for the "[VAD] end" line. */
    if (para != NULL)
    {
        m_asr_trace_pcm((const int16_t *)((uint32_t *)para)[0], AUDIO_CAP_POINT_NUM_PER_FRM);
    }
    #if 0
    uint32_t* data = (uint32_t*)para;
    int16_t* voice = (int16_t*)data[0];
    ci_logdebug(LOG_ASR, "num = %d  %d %d %d\n", data[1], voice[0], voice[1], voice[2]);
    #endif
}


#if 0
int set_pcm_vad_mark_flag_set_vad_state(short *pcm_data,int frame_len,int vad_state)
{
    #if VAD_PCM_MARK_EN
    static int vad_start_marked = 0;//vad counts three frames, here to avoid repeatedly outputting the label three times
    static int vad_end_marked = 0;
    
    if((1 == vad_state)&&(0 == vad_start_marked))
    {
        vad_start_marked = 1;
    	for(int i = 0;i < frame_len;i++)
        {
            pcm_data[i] = 30000;        
        }
        // ci_logdebug(LOG_ASR, "set vad start flag\n");
        vad_end_marked = 0;
    }
    
    if((2 == vad_state)&&(0 == vad_end_marked))
    {
        vad_end_marked = 1;
        
    	for(int i = 0;i < frame_len;i++)
        {
            pcm_data[i] = -30000;        
        }
        vad_start_marked = 0;
        // ci_logdebug(LOG_ASR, "set vad end flag\n");
    }
    #endif

    return 0;
}



/*******************************************************************************
    *Function: vad start function call
    *Parameters: pdata data pointer pdata[0]:vadstart-addr,pdata[1]:frame number
    *Return: 0
    *Note: none
*******************************************************************************/
int vadstart_callback(unsigned int *pdata, int line)
{
    ciss_set(CI_SS_CWSL_OUTPUT_FLAG, 0);     //Clear the output flag on abnormal CWSL identification.
    return 0;
}

/*******************************************************************************
    *Function: vad process function call
    *Parameters: pdata data pointer pdata[0]:vadcur-addr,pdata[1]:frms
    *Return: 0
    *Note: none
*******************************************************************************/
int vadprocess_callback(unsigned int *pdata, int line)
{
    return 0;
}


extern void vad_light_off(void);
/*******************************************************************************
    *Function: vad end function call
    *Parameters: pdata data pointer pdata[0]:vadend-addr
            pdata[1]:vad end end type 0 hardware vad end, 1 timeout vad end, 2 asr
             3. System (release asr, pause asr, etc.)
    *Return: 0
    *Note: none
*******************************************************************************/
int vadend_callback(unsigned int *pdata, int line)
{
    // vad_light_off();
    return 0;
}


int computevad_callback(int asrpcmbuf_addr, int pcm_byte_size, short asrfrmshift, unsigned int asrpcmbuf_start_addr, unsigned int asrpcmbuf_end_addr)
{
    return 0;
}
#endif


/***************** (C) COPYRIGHT Chipintelli Technology Co., Ltd. *****END OF FILE****/
