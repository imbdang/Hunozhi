#ifndef CI_AUDIO_WRAPFFT_H
#define CI_AUDIO_WRAPFFT_H
#include <stdbool.h>
#include "romlib_api.h"

#define HPF_CUT_OFF_FREQ (1) //The cutoff frequency of fft_hpf is 31.25*HPF_CUT_OFF_FREQ
typedef struct
{
    float real;
    float image;
} Complex;
typedef struct
{
    //Initialization parameters
    int sample_frequency;          //Sampling rate
    int frame_size;                //window length
    int frame_shift;               //frame shift
    int fft_frm_size;              //fft Enter the number of points of the effective length
    int fft_size;                  //The number of positive frequency component points of fft + the number of DC component points
    int result_out_channel;        //ifft output channel number
    
    int psd_compute_channel_num; //Calculate the number of psd channels;
    bool time_pre_emphasis_enable; //Whether to perform time domain pre-emphasis, it is used for 16k sampling rate, and frequency domain pre-emphasis is used for 32k sampling rate.
    bool downsampled_enable;       //Whether to perform 32k-16k downsampling processing
    bool fe_psd_enable;            //Whether to calculate psd to calculate features
    
} stft_istft_config_t;
typedef struct
{
    stft_istft_config_t *module_config;
    int mic_channel_num;
    int ref_channel_num;

    int iis_input_frame_len; //Input frame length, 32k samples 320 sampling points, 16k samples 160 sampling points, the size of this value is consistent with the frame shift frame_shift size in stft!

    int frame_overlap_size;
    int fft_size; //Used for subsequent algorithm modules
    short sg_last_pcm;
    short *mic[4];
    short *ref[2];

    short *frame_mic_data[4];
    short *frame_ref_data[2];

    short *dst[2]; //Dual channel output use

    float *fft_mic_out[4];
    float *fft_ref_out[2];
    //float *window;
    short *fix_window;
    float *ifft_result_buf;
    float *ifft_tmp_buf[2];
    float *adjust_gain;
    float *psd[2];
    float *fft_buf_tmp;

    riscv_rfft_fast_instance_f32 S;
} ci_wrapfft_audio;

#ifdef __cplusplus
extern "C"
{
#endif

    int ci_stft_istft_module_version(void);
    void *ci_stft_create(void *module_config, void *wrapfft_audio_t);
    void *ci_istft_create(void *module_config, void *wrapfft_audio_t);

    int ci_istft_deal(void *handle, void *wrapfft_audio);
    int ci_stft_deal(void *handle, void *wrapfft_audio);

    void ci_stft_istft_destroy(void *handle);

#ifdef __cplusplus
}
#endif

#endif /* CI_AUDIO_WRAPFFT_H */
