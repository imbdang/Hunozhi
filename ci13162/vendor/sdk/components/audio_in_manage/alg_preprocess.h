/**
  ******************************************************************************
  * @file    alg_preprocess.h
  * @version V1.0.0
  * @date    2019.04.04
  * @brief 
  ******************************************************************************
  */

#ifndef ALG_PREPROCESS_H
#define ALG_PREPROCESS_H

#include <stdbool.h>



typedef enum
{
  MICL = 0,
  MICR,
  REFL,
  REFR,
  DST1,
  DST2
} audio_channel_model;
typedef struct
{
  bool iis_out_enable;                   //Whether to output 16k audio signal through iis.
  audio_channel_model iis_left_channel;  //The left channel outputs audio.
  audio_channel_model iis_right_channel; //The right channel outputs audio.
  bool vad_mark_enable;                  //Whether to include a vad tag. By default, the left channel outputs a vad tag.
  bool ssp_dst_cover_micl_enble;         //The processed audio dst covers the original micl data and is transmitted from the cpu core to the bnpu core, 16k sample data
} iis_out_audio_config_t;

typedef struct
{
  int frame_length;    //Input data frame length
  int mic_channel_num; //mic: The number of channels of the microphone signal
  int ref_channel_num; //ref: number of channels of reference signal
//   short *mic_data; //Data address of microphone signal
//   short *ref_data; //Data address of reference signal
  //mic_model_enum mic_model;
} audio_capture_t;

typedef void *(*func_init_t)(void *, void *);
typedef int (*func_process_t)(void *, void *);

typedef struct
{
  func_init_t func_init;       //ssp module initialization function
  func_process_t func_process; //ssp module running function
  void *module_config;         //ssp module configuration parameter structure address
  void *handle;                //ssp module handle
} ci_ssp_st;

//ssp_module registration
typedef struct
{
    audio_capture_t* audio_capture;
	ci_ssp_st* ci_ssp;
	int module_num;                //ssp module handle
} ci_ssp_registe_t;

// typedef struct ci_ssp_config_st {
// 	//ci_ssp_st hpf;
// 	ci_ssp_st alc_auto_switch; //alc_dynamic alc
// 	ci_ssp_st stft;					      //fft
// 	ci_ssp_st aec;					      //AEC
// 	ci_ssp_st doa;					      //DOA
// 	ci_ssp_st dereverb;				    //DEREVERB
// 	ci_ssp_st bf;
// 	ci_ssp_st denoise;				    //DENOISE
// 	ci_ssp_st istft;				      //ifft
// 	ci_ssp_st iis_out_audio; //Audio output module
// }ci_ssp_config_t;
typedef struct ci_ssp_config_st {
	ci_ssp_st stft;					      //fft
	ci_ssp_st istft;				      //ifft
}ci_ssp_config_t;

#ifdef __cplusplus
extern "C"
{
#endif
  /**
 * @brief stftShort-time Fourier transform module initialization.
 * 
 * @param module_config Module parameter configuration.
 * @param wrapfft_audio_t Audio processing data stream handle.
 * @return stft_istftModule handle, this handle is reused with the audio processing data stream handle.
 */
  void *ci_stft_module_init(void *module_config, void *wrapfft_audio_t);
  /**
 * @brief stftmodule execution.
 * 
 * @param module_config Module parameter configuration.
 * @param wrapfft_audio_t Audio processing data stream handle.
 * @return Return to running status.
 */
  int ci_stft_processing(void *handle, void *wrapfft_audio_t);
  /**
 * @brief istftInitialization of the inverse short-time Fourier transform module.
 * 
 * @param module_config Module parameter configuration.
 * @param wrapfft_audio_t Audio processing data stream handle.
 * @return stft_istftModule handle.
 */
  void *ci_istft_module_init(void *module_config, void *wrapfft_audio_t);
  /**
 * @brief istftmodule execution.
 * 
 * @param module_config Module parameter configuration.
 * @param wrapfft_audio_t Audio processing data stream handle.
 * @return Return to running status.
 */
  int ci_istft_processing(void *handle, void *wrapfft_audio_t);
  /**
 * @brief denoiseModule initialization.
 * 
 * @param module_config Module parameter configuration.
 * @param wrapfft_audio_t Audio processing data stream handle.
 * @return denoiseModule handle.
 */
  void *ci_denoise_module_init(void *module_config, void *wrapfft_audio_t);
  /**
 * @brief denoisemodule execution.
 * 
 * @param module_config Module parameter configuration.
 * @param wrapfft_audio_t Audio processing data stream handle.
 * @return Return to running status.
 */
  int ci_denoise_processing(void *handle, void *wrapfft_audio_t);

  /**
* @brief aecModule initialization.
*
* @param module_config Module parameter configuration.
* @param wrapfft_audio_t Audio processing data stream handle.
* @return aecModule handle.
*/
  void* ci_bf_module_init(void* module_config, void* wrapfft_audio_t);
  /**
 * @brief beamformingModule initialization.
 * 
 * @param module_config Module parameter configuration.
 * @param wrapfft_audio_t Audio processing data stream handle.
 * @return beamformingModule handle.
 */

  int ci_bf_processing(void *handle, void* wrapfft_audio_t);
  /**
 * @brief beamformingmodule execution.
 * 
 * @param module_config Module parameter configuration.
 * @param wrapfft_audio_t Audio processing data stream handle.
 * @return Return to running status.
 */
  void* ci_dereverb_module_init(void* module_config, void* wrapfft_audio_t);
  int ci_dereverb_processing(void* handle, void* wrapfft_audio_t);

  void* ci_doa_module_init(void* module_config, void* wrapfft_audio_t);
  int ci_doa_processing(void* handle, void* wrapfft_audio_t);

  void* ci_aec_module_init(void* handle, void* wrapfft_audio_t);
  /**
* @brief aecmodule execution.
*
* @param module_config Module parameter configuration.
* @param wrapfft_audio_t Audio processing data stream handle.
* @return Return to running status.
*/
  int ci_aec_processing(void* handle, void* wrapfft_audio_t);

  /**
 * @brief Voice front-end signal processing ssp module initialization.
 * 
 * @param module_config Module parameter configuration.
 * @param wrapfft_audio_t Audio processing data stream handle.
 * @return sspModule handle.
 */
  void ci_ssp_init();
  /**
 * @brief sspmodule execution.
 * 
 * @param module_config Module parameter configuration.
 * @param wrapfft_audio_t Audio processing data stream handle.
 * @return Return to running status.
 */
  int ci_ssp_processing();
  /**
 * @brief Recognition feature extraction stft module initialization.
 * 
 * @param module_config Module parameter configuration.
 * @param wrapfft_audio_t Audio processing data stream handle.
 * @return sspModule handle.
 */
  void ci_asr_fe_stft_init(void);
  /**
 * @brief The recognition feature extraction asr_fe module is executed.
 * 
 * @param src_data Enter data.
 * @param wrapfft_audio_t Enter the frame length.
 * @return Return to running status.
 */
  int ci_asr_fe_processing(short *src_data, int frame_length);
  /**
 * @brief iis_out_audioModule initialization.
 * 
 * @param module_config Module parameter configuration.
 * @param wrapfft_audio_t Audio processing data stream handle.
 * @return iis_out_audioModule handle.
 */
  void *ci_iis_out_audio_module_init(void *module_config, void *wrapfft_audio_t);
  /**
 * @brief iis_out_audiomodule execution.
 * 
 * @param module_config Module parameter configuration.
 * @param wrapfft_audio_t Audio processing data stream handle.
 * @return Return to running status.
 */
  int ci_iis_out_audio_processing(void *handle, void *wrapfft_audio_t);

  void *ci_alc_auto_switch_module_init(void *module_config, void *wrapfft_audio_t);

  int ci_alc_auto_switch_processing(void *handle, void *wrapfft_audio_t);
  void set_ssp_registe(audio_capture_t* audio_capture, ci_ssp_st* ci_ssp, int module_num);
#ifdef __cplusplus
}
#endif

#endif /* ALG_PREPROCESS_H */
