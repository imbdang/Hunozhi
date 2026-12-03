/**
 * @file ci_denoise.h
 * @brief 
 * @version V1.0.0
 * @date 2019.07.09
 * 
 * @copyright Copyright (c) 2019 Chipintelli Technology Co., Ltd.
 * 
 */
#ifndef CI_DENOISE_H
#define CI_DENOISE_H

/**
 * @addtogroup denoise
 * @{
 */

typedef struct
{
    //Initialization parameters
    float start_Hz; //Noise reduction starting frequency unit Hz
    float end_Hz;   //Noise reduction end frequency unit Hz
    float fre_resolution;//Frequency domain resolution unit Hz: default 31.25Hz
    int aggr_mode; //The default is 1. The effect level of algorithm processing: 0, 1, 2. The processing effect is gradually enhanced, and the distortion will become larger.
 
    float set_denoise_threshold; //Noise reduction threshold setting, the default value is 3200  
    int set_denoise_thr_window_size;//Noise reduction threshold setting judgment window length, the default value is 20
    

} denoise_config_t;

#ifdef __cplusplus
extern "C"
{
#endif

    /**
     * @brief  Get the current version number
     * 
     * @return int, version number id, for example, 10000 means 1.00.00;
     */
    int ci_denoise_version(void);

    /**
     * @brief        Initialization module
     * 
     * @return int   Not equal to NULL: initialization successful, other: initialization exception exists
     */
    void *ci_denoise_create(void *module_config);

    /**
     * @brief            Noise reduction processing<br>
     * @param fft_in     The data comes from mic, and the data is a frequency domain signal
     * @param fft_out    The data is output after noise reduction processing. The data is a frequency domain signal.
     * @return int       0: The noise reduction process is normal; Others: An abnormality occurs during the noise reduction process.
     */
    int ci_denoise_deal(void *handle, float *fft_in, float *fft_out);

    /**
 	 * @brief				Noise reduction threshold setting
     * 
     * @param denoise_threshold    The threshold value determines whether to perform noise reduction in the current noisy environment. The default value is 4.5
     * @window_size The window size is used to process and determine whether to perform noise reduction. The default value is 20
     * @return int          0: The noise reduction threshold is set successfully; Others: The noise reduction threshold setting fails
     */
    int ci_denoise_set_threshold(void *handle, float api_denoise_threshold, int api_decide_frame_len);

    
    float get_tmp_snr(void);
    float get_noise_estimation(void);
    int ci_denoise_config_performance(void *handle, float denoise_alpha_l, float denoise_alpha_m, float denoise_alpha_s, float denoise_beta, float denoise_G_min);

#ifdef __cplusplus
}
#endif

/** @} */

#endif //CI_DENOISE_H
