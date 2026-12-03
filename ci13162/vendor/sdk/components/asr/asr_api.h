/**
 * @file asr_api.h
 * @brief asr System external interface usage and description
 * @version V1.0.1
 * @date 2019-08-02
 * 
 * @copyright Copyright (c) 2019 Chipintelli Technology Co., Ltd.
 * 
 */
#ifndef __ASR_API_H
#define __ASR_API_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @addtogroup asr
 * @{
 */


/**
 * @brief asr After the system restarts, you can directly call asrtop_asrtop_asr_system_start for the first time to start the system;
 * After asr is started, it is forbidden to call it alone. This function can only be called after asrtop_asr_system_release is called successfully.
 * 
 * @param lg_model_addr0 Language model base address, supports flash, SRAM, PSRAM mapped addresses, will be determined internally
 * Whether to load
 * @param lg_model_size0 Language model size
 * @param ac_model_addr Acoustic model base address, supports flash, PSRAM mapping address, internally determines whether to configure qspi
 * Corresponding to dnn mode parameters
 * @param ac_model_size Acoustic model size
 * @param pdata pdata[0]: dnn output bit width configuration, 1: 8bit, other 16bit (default 16bit),
 *              pdata[1]: 0: pdata[2],pdata[3] parameters are invalid, 1: pdata[2],pdata[3],pdata[4] parameters are valid, the second network language model parameter
 *              pdata[2]: lg_model_addr1 language model base address, supports flash, SRAM, PSRAM mapping addresses, will be determined internally
 *              pdata[3]: lg_model_size1 language model size   
 *              pdata[4]: Create the model index number to start
 *              pdata[5]~: reserved
 * @return int 0 asr The system loading model starts successfully; -1 asr The system loading model fails to start
 */
// extern int asrtop_asr_system_start(unsigned int lg_model_addr0,unsigned int lg_model_size0,
//     unsigned int ac_model_addr,unsigned int ac_model_size,void* pdata);


/**
 * @brief Release the asr system, fe output cache, mel coefficient cache, cmvn internal operation cache, window function cache,
 * DNN output cache, the cache used by the decoder is all released. After the release is successful, the asr system does not process the voice (does not affect
 * flash use), you must call asrasrtop_asr_system_start to restore the operation of asr
 * 
 * @return int 0 asr system release successful; -1 asr system release failed
 */
extern int asrtop_asr_system_release(void);    
    

/**
 * @brief Pause. Run the asr system. After the pause is successful, the remaining voice-related information in the asr system will be cleared.
 * Voice is no longer processed (does not affect the use of flash) until asrtop_asr_system_continue is called
 * To run the asr system again, it must be called paired with asrtop_asr_system_continue.
 * 
 * @return int 0
 */
extern int asrtop_asr_system_pause(void);    
    
/**
 * @brief Continue to run the asr system. You must call asrtop_asr_system_pause successfully before calling this function.
 * Individual calls are prohibited
 * @return int 0
 */
extern int asrtop_asr_system_continue(void);    

#if 0//This status can be obtained through the information sharing module
/**
 * @brief Get asr startup flag
 * 
 * @return int 0: Startup not completed; 1: Startup completed
 */
extern int asrtop_is_startup_done(void);
#endif


/**
 * @brief Check whether the asr system is busy and process voice
 * 
 * @return int 0 free, 1 busy
 */
extern int asrtop_sys_isbusy(void);

/**
 * @brief Get the number of frames that the asr system has decoded
 * 
 * @return short Frames
 */
extern short asrtop_get_decode_pcm_finished_frame(void);

/**
 * @brief asrtop cmvn iteration coefficient configuration of fe (for debugging)
 * 
 * @param alpha Iteration coefficient (0~1)
 * @return int 0 configuration successful, -1 configuration failed
 */
extern int asrtop_cmvn_update_weight_config(float alpha);

/**
 * @brief asrtop tdvad's base_energy coefficient configuration
 * 
 * @param base_energy coefficient
 * @return int 0 configuration successful, -1 configuration failed
 */
extern int asrtop_tdvad_base_energy_cfg(float base_energy); 






/**
 * @brief asrtop tdvad's vad end condition frame number configuration
 * 
 * @param vadend_frames vad end frame number
 * @return int 0 configuration successful, -1 configuration failed
 */
extern int asrtop_tdvad_vadend_frames_cfg(int vadend_frames); 

/**
 * @brief  asrIdentify scoring mode configuration
 * 
 * @param confidence_mode Configuration mode, 0 average mode, -1 maximum mode 
 * @return int 0 configuration successful, -1 configuration failed
 */
extern int asrtop_dynamic_confidence_mode_cfg(int confidence_mode);

/**
 * @brief  asrIdentify startup tasks
 * 
 * @param 
 * @return None
 */
// extern void asr_system_startup_task(void* p);

/**
 * @brief  asrVersion query
 * 
 * @param version_buf At least 80 bytes
 * @return None
 */
int get_asr_sys_verinfo(char* version_buf);

/**
 * @brief  Set the confidence level and valid times threshold for a single command word
 * 
 * @param short confidence_thr（16-24）,short confidence_thr（>9）
 * @return 0
 */
 extern int set_asr_sigle_word_confidence_count_threshold(short confidence_thr, unsigned char valid_count_thr);
 /* @brief asr System model creation, independent use, model creation does not affect the use of external flash
 * 
 * @param lg_model_addr Language model base address, supports flash, SRAM, PSRAM mapped addresses, will be determined internally
 * Whether to load
 * @param lg_model_size Language model size
 * @param ac_model_addr Acoustic model base address, supports flash, PSRAM mapping address, internally determines whether to configure qspi
 * Corresponding to dnn mode parameters
 * @param ac_model_size  Acoustic model size
 * @param pdata pdata[0]: dnn output bit width configuration, 1: 8bit, other 16bit (default 16bit)
 *              pdata[1]: 0: pdata[2],pdata[3] parameters are invalid, 1: pdata[2],pdata[3],pdata[4] parameters are valid, the second network language model parameter
 *              pdata[2]: lg_model_addr1 language model base address, supports flash, SRAM, PSRAM mapping addresses, will be determined internally
 *              pdata[3]: lg_model_size1 language model size   
 *              pdata[4]: Create the model index number to start
 *              pdata[5]~: reserved
 * @return int 0 creates successfully; -1 creates fails
 */
int asrtop_asr_system_litecreate(unsigned int lg_model_addr,unsigned int lg_model_size,
    unsigned int ac_model_addr,unsigned int ac_model_size,void* pdata);

/**
 * @brief  
 * 
 * @param none
 * @return 0 success, -1 failure
 */    
extern int asr_dynamic_skip_close(void);

/**
 * @brief  
 *  The USE_ASR_DY_SKP_EN macro must be enabled
 * @param none 
 * @return 0 success, -1 failure
 */
extern int asr_dynamic_skip_open(void);    
    
    
extern int dynmic_confidence_config(int min,int max,int step);
extern int dynmic_confidence_en_cfg(int en_cfg);
// extern void asr_system_startup_task(void* p);

extern void decoder_port_inner_rpmsg_init(void);
extern void dnn_nuclear_com_outside_port_init(void);
extern void asr_top_nuclear_com_outside_port_init(void);
extern void vad_fe_nuclear_com_outside_port_init(void);
extern void codec_manage_inner_port_init(void);


/** @} */

#ifdef __cplusplus
}
#endif

#endif //__ASR_API_H

/***************** (C) COPYRIGHT Chipintelli Technology Co., Ltd. *****END OF FILE****/

