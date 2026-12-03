/**
 * @file alc_auto_switch.h
 * @brief 
 * @version V1.0.0
 * @date 2021.05.14
 * 
 * @copyright Copyright (c) 2021 Chipintelli Technology Co., Ltd.
 * 
 */
#ifndef ALC_AUTO_SWITCH_H
#define ALC_AUTO_SWITCH_H

typedef enum
{
      NON_STATIONARY_BAN = 0, //Unsteady-state noise is strictly controlled, and alc_auto_switch operations are not performed as much as possible.
      STATIONARY_BAN,         //Steady-state noise is strictly controlled and alc_auto_switch operations are not performed as much as possible.
      NORMAL,                 //Normal mode, controlled according to the set threshold value
} alc_auto_switch_ban_mode_t;
typedef struct
{
      alc_auto_switch_ban_mode_t alc_auto_switch_ban_mode; //Steady state and non-steady state are handled separately, and alc_auto_switch operation is not required.
      int alc_auto_frame_size;                             //The number of sampling points of the input data is 320 for 3rd generation and 2.5th generation, and 256 for 2nd generation.
      float thr_for_non_stationary_on;                     //The upper threshold corresponding to unsteady noise, defaults to 10000, //approximately corresponds to 68dB in the news alc on state.
      float thr_for_non_stationary_off;                    //The corresponding lower threshold under unsteady noise, defaults to 3000, //approximately corresponds to 65dB in the news alc off state.
      float thr_for_stationary_on;                         //The corresponding upper threshold under steady-state noise, the default is 7000 //Approximately corresponding to 65dB in the steady-state alc on state. That is, the background energy of alc on is continuously higher than 65dB in steady state and can be turned on.
      float thr_for_stationary_off;                        //The corresponding lower threshold under steady-state noise, the default is 1000 //Approximately corresponding to 61~62dB in the steady-state alc_off state. That is, the background capability of steady-state alc off lasts for the first 61~62dB and can be turned off.
      int alc_off_codec_adc_gain;                          //The pag gain defaults to 20 when alc is turned off.
} alc_auto_switch_config_t;

/**
 * @addtogroup alc_auto_switch
 * @{
 */

/**
     * @brief  initialization function
     *
     * @return void*, return pointer;
     */

extern void *alc_auto_switch_create(void *module_config);
/**
     * @brief  Get the current version number
     * 
     * @return int, version number id, for example, 10000 means 1.00.00;
     */
extern int get_alc_auto_switch_version();
/**
      * @brief  call function
      * @param  hd handle
      * @return int, returns 0 if the operation is successful;
      */
extern int switch_alc_state_automatic(void *hd, short *pcm, int length);

/**
      * @brief  Threshold setting
      * @param  hd handle
      * @param  pcm_back_on     Background energy threshold value for entering alc off in alc_on state
      * @param  pcm_back_off    Background energy threshold value for entering alc on in alc_off state
      * @param  pcm_max_on      The maximum energy threshold for entering alc off in alc_on state
      * @param  pcm_max_off     The maximum energy threshold for entering alc on in alc_off state
      */
extern void set_th_for_alc_auto_switch(void *hd, float pcm_back_on, float pcm_back_off, float pcm_max_on, float pcm_max_off);

/**
     * @brief  Threshold setting
     * @param  hd handle
     * @param  pcm_back_on     Background energy threshold value for entering alc off in alc_on state
     * @param  pcm_back_off    Background energy threshold value for entering alc on in alc_off state
     */
extern void set_th_for_stationary(void *hd, float pcm_back_on, float pcm_back_off);

/**
      * @brief  Threshold setting
      * @param  hd handle
      * @param  pcm_max_on      The maximum energy threshold for entering alc off in alc_on state
      * @param  pcm_max_off     The maximum energy threshold for entering alc on in alc_off state
      */
extern void set_th_for_non_stationary(void *hd, float pcm_max_on, float pcm_max_off);

#endif //ALC_AUTO_SWITCH_H
