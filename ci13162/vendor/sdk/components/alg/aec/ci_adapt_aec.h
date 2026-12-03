/**
 * @file ci_adapt_aec.h
 * @brief 
 * @version V1.0.0
 * @date 2019.07.09
 * 
 * @copyright Copyright (c) 2019 Chipintelli Technology Co., Ltd.
 * 
 */
#ifndef CI_ADAPT_AEC_H
#define CI_ADAPT_AEC_H

/**
 * @addtogroup aec
 * @{
 */

typedef enum
{
    ENABLE_PLAYING_STATE_MODE=0,//AEC control based on broadcast status
    COMPUTE_REF_AMPL_MODE,//AEC control based on reference amplitude  
}aec_control_mode_t;
typedef struct
{
    //Initialization parameters
    int fft_size;//Number of frequency points processed in frequency domain
    int mic_channel_num;//Number of microphone signal channels
    int ref_channel_num;//Number of reference signal channels
    
    int nlp_flag;//The nonlinear processing module selects the mode. Mode 2 is used by default. 0: Not used. 1: The distortion will be greater when using mode 1. 2: The distortion will be smaller when using mode 2. 3: Use mode 2 first and then use mode 1.
    int aggr_mode; //Default is 1. The effect level of algorithm processing is: 0, 1, 2. The processing effect is enhanced in sequence, and the computing power and memory will also be increased in sequence.
    
    float aec_gain;//Gain value
    float aec_enable_threshold;//Threshold
    float aec_mic_div_ref_thr;//AEC threshold basic value, reference and microphone amplitude ratio

    int alc_off_codec_adc_gain_mic; 
    int alc_off_codec_adc_gain_ref;
    
    aec_control_mode_t aec_control_mode ;
}aec_config_t;

 
 
#ifdef __cplusplus
extern "C" {
#endif

    /**
     * @brief       Get the current version number
     * 
     * @return int  Version number id, for example, 10000 means 1.00.00;
     */
    int ci_adapt_aec_version( void );

    /**
     * @brief                       Create module
     * 
     * @param fft_size              The default fft setting of 512 points is symmetrical 256 points; 
     * @param mic_channel_num       The number of mic channels defaults to 1;
     * @param ref_channel_num       The number of channels of the reference signal defaults to 1;
     * @return void* NULL: Failure; Others: Success.
     */
    void* ci_aec_create(void* module_config);

    /**
     * @brief           release module
     * 
     * @param handle    module handle
     * @return          void
     */
    void* ci_adapt_aec_destroy( void *handle );

    
    /**
     * @brief                   AECprocessing module
     * @param handle            module handle;
    
     * @param fft_mic_in        Frequency domain input of mic signal;
     * @param fft_ref_in        ref reference signal frequency domain input;
     * @param fft_out           Frequency domain output of AEC processed signals;
     * @return int              0: The AEC algorithm processing module is running normally; others: An abnormality occurs in the AEC algorithm processing process.
     */
    int ci_adapt_aec_deal(void* handle, float** fft_mic_in, float** fft_ref_in, float** fft_out);
    void set_nlp_flag_api(int flag);
    void set_para_api(int alpha_l, int deta_d);
   
#ifdef __cplusplus
}
#endif

/** @} */


#endif /* CI_ADAPT_AEC_H */
