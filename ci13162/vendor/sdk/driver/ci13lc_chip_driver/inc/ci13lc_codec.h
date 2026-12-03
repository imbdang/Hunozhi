/**
 * @file ci13lc_codec.h
 * @brief CI13LC Inner codec driver header file
 * @version 0.1
 * @date 2019-05-10
 * 
 * @copyright Copyright (c) 2019  Chipintelli Technology Co., Ltd.
 * 
 */
#ifndef __CI13LC_CODEC_H
#define __CI13LC_CODEC_H

#include "ci_system.h"
#include <stdbool.h>
#include <math.h>


#define USE_CI13LC_ALC 0

#ifdef __cplusplus
 extern "C" {
#endif


#if 1
/**
 * @brief inner CODEC precharge current
 * 
 */
typedef enum
{
    INNER_CODEC_CURRENT_I   = 0x80,
    INNER_CODEC_CURRENT_2I  = 0x40,
    INNER_CODEC_CURRENT_4I  = 0x20,
    INNER_CODEC_CURRENT_8I  = 0x10,
    INNER_CODEC_CURRENT_16I = 0x08,
    INNER_CODEC_CURRENT_32I = 0x04,
    INNER_CODEC_CURRENT_64I = 0x02,
    INNER_CODEC_CURRENT_128I= 0x01,
        
}inner_codec_current_t;


/**
 * @brief inner CODEC high pass filter cutoff frequency setting
 * 
 */
typedef enum
{
    //!The CODEC high-pass filter cutoff frequency is set to 20Hz
    INNER_CODEC_HIGHPASS_CUT_OFF_20HZ = 0,
    //!The CODEC high-pass filter cutoff frequency is set to 245Hz
    INNER_CODEC_HIGHPASS_CUT_OFF_245HZ = 1,
    //!The CODEC high-pass filter cutoff frequency is set to 612Hz
    INNER_CODEC_HIGHPASS_CUT_OFF_612HZ  = 2, 
    //!CODEC high-pass filter cutoff frequency is set to 1Hz
    INNER_CODEC_HIGHPASS_CUT_OFF_1HZ  = 3, 
}inner_codec_highpass_cut_off_t;


/**
 * @brief inner CODEC ALC judgment signal selection
 * 
 */
typedef enum
{
    //!The ALC judgment signal comes from before the high-pass filter (and also before the digital gain)
    INNER_CODEC_ALC_JUDGE_BEFOR_HIGHPASS = 0,
    //!The ALC judgment signal comes from after the high-pass filter (also after the digital gain)
    INNER_CODEC_ALC_JUDGE_AFTER_HIGHPASS = 1,
}inner_codec_alc_judge_t;


/**
 * @brief inner codec low pass filter type selection (previously fixed 6.67K low pass)
 * 
 */
typedef enum
{
    INNER_CODEC_LP_FILTER_IIR = 0,
    INNER_CODEC_LP_FILTER_FIR = 1,
}inner_codec_lp_filter_mode_t;


/**
 * @brief inner CODEC ALC mode setting
 * 
 */
typedef enum
{
    //!ALC normal mode
    INNER_CODEC_ALC_MODE_NORMAL = 0,
    //!ALC mode is jackway1
    INNER_CODEC_ALC_MODE_JACKWAY1 = 1,
    //!ALC mode is jackway2
    INNER_CODEC_ALC_MODE_JACKWAY2 = 2,
    //!ALC mode is jackway3
    INNER_CODEC_ALC_MODE_JACKWAY3 = 3,
}inner_codec_alc_mode_t;


/**
 * @brief inner CODEC uses or does not apply inner CODEC's own ALC to control the gain of its analog PGA.
 * 
 */
typedef enum
{
    //!Control PGA gain without using ALC
    INNER_CODEC_WONT_USE_ALC_CONTROL_PGA_GAIN = 0,
    //!Using ALC to control PGA gain
    INNER_CODEC_USE_ALC_CONTROL_PGA_GAIN,
}inner_codec_use_alc_control_pgagain_t;



/**
 * @ingroup ci13lc_chip_driver
 * @defgroup ci13lc_codec ci13lc_codec
 * @brief CI13LCChip inner CODEC driver
 * @{
 */


/**
 * @brief inner CODEC master-slave mode setting
 * 
 */
typedef enum
{
    //!CODEC master mode
    INNER_CODEC_MODE_MASTER = 3,
    //!CODEC slave mode
    INNER_CODEC_MODE_SLAVE  = 0,      
}inner_codec_mode_t;


/**
 * @brief inner CODEC data window width
 * 
 */
typedef enum
{
    //!The data window width is 32bit
    INNER_CODEC_FRAME_LEN_32BIT = 3,
    //!The data window width is 24bit
    INNER_CODEC_FRAME_LEN_24BIT = 2,
}inner_codec_frame_1_2len_t;


/**
 * @brief inner CODEC effective data width
 * 
 */
typedef enum
{
    //!The effective data width is 32bit
    INNER_CODEC_VALID_LEN_32BIT = 3,
    //!The effective data width is 24bit
    INNER_CODEC_VALID_LEN_24BIT = 2,
    //!The effective data width is 20 bits
    INNER_CODEC_VALID_LEN_20BIT = 1,
    //!The effective data width is 16bit
    INNER_CODEC_VALID_LEN_16BIT = 0,
}inner_codec_valid_word_len_t;


/**
 * @brief inner CODEC data format
 * 
 */
typedef enum
{
    //!The data format of inner codec is PCM format
    INNER_CODEC_I2S_DATA_FORMAT_PCM_MODE = 3,
    //!The data format of inner codec is standard I2S format
    INNER_CODEC_I2S_DATA_FORMAT_I2S_MODE = 2,
    //!The data format of inner codec is left-aligned format, which is not supported in slave mode.
    INNER_CODEC_I2S_DATA_FORMAT_LJ_MODE  = 1,
    //!The data format of inner codec is right-aligned format
    INNER_CODEC_I2S_DATA_FORMAT_RJ_MODE  = 0,
}inner_codec_i2s_data_famat_t;


/**
 * @brief inner CODEC MIC input terminal check score or single-ended mode setting
 * 
 */
typedef enum
{
    //!Input is differential input mode
    INNER_CODEC_INPUT_MODE_DIFF = 1,
    //!Input is single-ended input mode
    INNER_CODEC_INPUT_MODE_SINGGLE_ENDED = 2,
}inner_codec_input_mode_t;


/**
 * @brief inner CODEC MIC gain configuration
 * 
 */
typedef enum
{
    INNER_CODEC_MIC_AMP_0dB = 0,
    INNER_CODEC_MIC_AMP_6dB,
    INNER_CODEC_MIC_AMP_9dB,
    INNER_CODEC_MIC_AMP_12dB,
    INNER_CODEC_MIC_AMP_16dB,
    INNER_CODEC_MIC_AMP_20dB,
}inner_codec_mic_amplify_t;


/**
 * @brief inner CODEC sampling rate setting
 * 
 */
typedef enum
{
    //!Sampling rate 96K
    INNER_CODEC_SAMPLERATE_96K = 0,
    //!Sampling rate 48K
    INNER_CODEC_SAMPLERATE_48K = 1,
    //!Sampling rate 44.1K
    INNER_CODEC_SAMPLERATE_44_1K = 2,
    //!Sampling rate 32K
    INNER_CODEC_SAMPLERATE_32K = 3,
    //!Sampling rate 24K
    INNER_CODEC_SAMPLERATE_24K = 4,
    //!Sampling rate 16K
    INNER_CODEC_SAMPLERATE_16K = 5,
    //!Sampling rate 12K
    INNER_CODEC_SAMPLERATE_12K = 6,
    //!Sampling rate 8K
    INNER_CODEC_SAMPLERATE_8K = 7,
}inner_codec_samplerate_t;


/**
 * @brief inner CODEC ALC hold time setting
 * 
 */
typedef enum
{
    //!ALC hold time 0
    INNER_CODEC_ALC_HOLD_TIME_0MS = 0,
    //!ALC hold time 2ms
    INNER_CODEC_ALC_HOLD_TIME_2MS = 1,
    //!ALC hold time 4ms
    INNER_CODEC_ALC_HOLD_TIME_4MS = 2,
    //!ALC hold time 8ms
    INNER_CODEC_ALC_HOLD_TIME_8MS = 3,
    //!ALC hold time 16ms
    INNER_CODEC_ALC_HOLD_TIME_16MS = 4,
    //!ALC hold time 32ms
    INNER_CODEC_ALC_HOLD_TIME_32MS = 5,
    //!ALC hold time 64ms
    INNER_CODEC_ALC_HOLD_TIME_64MS = 6,
    //!ALC hold time 128ms
    INNER_CODEC_ALC_HOLD_TIME_128MS = 7,
    //!ALC hold time 256ms
    INNER_CODEC_ALC_HOLD_TIME_256MS = 8,
    //!ALC hold time 512ms
    INNER_CODEC_ALC_HOLD_TIME_512MS = 9,
    //!ALC hold time 1024ms
    INNER_CODEC_ALC_HOLD_TIME_1024MS = 10,
}inner_codec_alc_hold_time_t;


/**
 * @brief inner CODEC ALC decay time configuration
 * 
 */
typedef enum
{
    //!ALC decay time 500us
    INNER_CODEC_ALC_DECAY_TIME_500US = 0,
    //!ALC decay time 1ms
    INNER_CODEC_ALC_DECAY_TIME_1MS = 1,
    //!ALC decay time 2ms
    INNER_CODEC_ALC_DECAY_TIME_2MS = 2,
    //!ALC decay time 4ms
    INNER_CODEC_ALC_DECAY_TIME_4MS = 3,
    //!ALC decay time 8ms
    INNER_CODEC_ALC_DECAY_TIME_8MS = 4,
    //!ALC decay time 16ms
    INNER_CODEC_ALC_DECAY_TIME_16MS = 5,
    //!ALC decay time 32ms
    INNER_CODEC_ALC_DECAY_TIME_32MS = 6,
    //!ALC decay time 64ms
    INNER_CODEC_ALC_DECAY_TIME_64MS = 7,
    //!ALC decay time 128ms
    INNER_CODEC_ALC_DECAY_TIME_128MS = 8,
    //!ALC decay time 256ms
    INNER_CODEC_ALC_DECAY_TIME_256MS = 9,
    //!ALC decay time 512ms
    INNER_CODEC_ALC_DECAY_TIME_512MS = 10,
}inner_codec_alc_decay_time_t;


/**
 * @brief inner CODEC ALC attack time setting
 * 
 */
typedef enum
{
    //!ALC attack time 125us
    INNER_CODEC_ALC_ATTACK_TIME_125US = 0,
    //!ALC attack time 250us
    INNER_CODEC_ALC_ATTACK_TIME_250US = 1,
    //!ALC attack time 500us
    INNER_CODEC_ALC_ATTACK_TIME_500US = 2,
    //!ALC attack time 1ms
    INNER_CODEC_ALC_ATTACK_TIME_1MS = 3,
    //!ALC attack time 2ms
    INNER_CODEC_ALC_ATTACK_TIME_2MS = 4,
    //!ALC attack time 4ms
    INNER_CODEC_ALC_ATTACK_TIME_4MS = 5,
    //!ALC attack time 8ms
    INNER_CODEC_ALC_ATTACK_TIME_8MS = 6,
    //!ALC attack time 16ms
    INNER_CODEC_ALC_ATTACK_TIME_16MS = 7,
    //!ALC attack time 32ms
    INNER_CODEC_ALC_ATTACK_TIME_32MS = 8,
    //!ALC attack time 64ms
    INNER_CODEC_ALC_ATTACK_TIME_64MS = 9,
    //!ALC attack time 128ms
    INNER_CODEC_ALC_ATTACK_TIME_128MS = 10,
}inner_codec_alc_attack_time_t;


/**
 * @brief inner CODEC ALC noise gate threshold
 * 
 */
typedef enum
{
    //!ALC noise threshold 39dB
    INNER_CODEC_NOISE_GATE_THRE_39dB = 0,
    //!ALC noise threshold 45dB
    INNER_CODEC_NOISE_GATE_THRE_45dB = 1,
    //!ALC noise threshold 51dB
    INNER_CODEC_NOISE_GATE_THRE_51dB = 2,
    //!ALC noise threshold 57dB
    INNER_CODEC_NOISE_GATE_THRE_57dB = 3,   
}inner_codec_noise_gate_threshold_t;


/**
 * @brief inner CODEC global switch
 * 
 */
typedef enum
{
    //!Open CODEC
    INNER_CODEC_GATE_ENABLE  =   1,
    //!Close CODEC
    INNER_CODEC_GATE_DISABLE =   0,
}inner_cedoc_gate_t;


/**
 * @brief inner CODEC channel settings
 * 
 */
typedef enum
{
    //!CODEC ALC left channel
    INNER_CODEC_LEFT_CHA = 0,
    //!CODEC ALC right channel
    INNER_CODEC_RIGHT_CHA = 1,
}inner_codec_cha_sel_t;


/**
 * @brief inner CODEC ALC maximum gain setting
 * 
 */
typedef enum
{
    //!ALC sets the PGA gain upper limit to -13.5dB
    INNER_CODEC_ALC_PGA_MAX_GAIN__13_5dB = 0,
    //!ALC sets the PGA gain upper limit to -7.5dB
    INNER_CODEC_ALC_PGA_MAX_GAIN__7_5dB = 1,
    //!ALC sets the PGA gain upper limit to -1.5dB
    INNER_CODEC_ALC_PGA_MAX_GAIN__1_5dB = 2,
    //!ALC sets the PGA gain upper limit to 4.5dB
    INNER_CODEC_ALC_PGA_MAX_GAIN_4_5dB  = 3,
    //!ALC sets the PGA gain upper limit to 10.5dB
    INNER_CODEC_ALC_PGA_MAX_GAIN_10_5dB = 4,
    //!ALC sets the PGA gain upper limit to 16.5dB
    INNER_CODEC_ALC_PGA_MAX_GAIN_16_5dB = 5,
    //!ALC sets the PGA gain upper limit to 22.5dB
    INNER_CODEC_ALC_PGA_MAX_GAIN_22_5dB = 6,
    //!ALC sets the PGA gain upper limit to 28.5dB
    INNER_CODEC_ALC_PGA_MAX_GAIN_28_5dB = 7,
}inner_codec_alc_pga_max_gain_t;



/**
 * @brief inner CODEC ALC minimum gain setting
 * 
 */
typedef enum
{
    //!ALC sets the PGA gain lower limit to -18dB
    INNER_CODEC_ALC_PGA_MIN_GAIN__18dB = 0,
    //!ALC sets the PGA gain lower limit to -12dB
    INNER_CODEC_ALC_PGA_MIN_GAIN__12dB = 1,
    //!ALC sets the PGA gain lower limit to -6dB
    INNER_CODEC_ALC_PGA_MIN_GAIN__6dB  = 2,
    //!ALC sets the PGA gain lower limit to 0dB
    INNER_CODEC_ALC_PGA_MIN_GAIN_0dB = 3,
    //!ALC sets the PGA gain lower limit to 6dB
    INNER_CODEC_ALC_PGA_MIN_GAIN_6dB = 4,
    //!ALC sets the PGA gain lower limit to 12dB
    INNER_CODEC_ALC_PGA_MIN_GAIN_12dB = 5,
    //!ALC sets the PGA gain lower limit to 18dB
    INNER_CODEC_ALC_PGA_MIN_GAIN_18dB = 6,
    //!ALC sets the PGA gain lower limit to 24dB
    INNER_CODEC_ALC_PGA_MIN_GAIN_24dB = 7,
}inner_codec_alc_pga_min_gain_t;


typedef enum
{
    INNER_CODEC_ALC_LEVEL_0dB  = 0x7fff,
    INNER_CODEC_ALC_LEVEL__0_5dB  = 0x78d6,
    INNER_CODEC_ALC_LEVEL__1dB  = 0x7213,
    INNER_CODEC_ALC_LEVEL__1_5dB  = 0x6bb1,
    INNER_CODEC_ALC_LEVEL__2dB  = 0x65ab,
    INNER_CODEC_ALC_LEVEL__2_5dB  = 0x5ffb,
    INNER_CODEC_ALC_LEVEL__3dB  = 0x5a9d,
    INNER_CODEC_ALC_LEVEL__3_5dB  = 0x558b,
    INNER_CODEC_ALC_LEVEL__4dB  = 0x50c2,
    INNER_CODEC_ALC_LEVEL__4_5dB  = 0x4c3e,
    INNER_CODEC_ALC_LEVEL__5dB  = 0x47fa,
    INNER_CODEC_ALC_LEVEL__5_5dB  = 0x43f3,
    INNER_CODEC_ALC_LEVEL__6dB  = 0x4026,
    INNER_CODEC_ALC_LEVEL__6_5dB  = 0x3c8f,
    INNER_CODEC_ALC_LEVEL__7dB  = 0x392c,
    INNER_CODEC_ALC_LEVEL__7_5dB  = 0x35f9,
    INNER_CODEC_ALC_LEVEL__8dB  = 0x32f4,
    INNER_CODEC_ALC_LEVEL__8_5dB  = 0x301b,
    INNER_CODEC_ALC_LEVEL__9dB  = 0x2d6a,
    INNER_CODEC_ALC_LEVEL__9_5dB  = 0x2adf,
    INNER_CODEC_ALC_LEVEL__10dB  = 0x2879,
    INNER_CODEC_ALC_LEVEL__10_5dB  = 0x2636,
    INNER_CODEC_ALC_LEVEL__11dB  = 0x2412,
    INNER_CODEC_ALC_LEVEL__11_5dB  = 0x220e,
    INNER_CODEC_ALC_LEVEL__12dB  = 0x2026,
    INNER_CODEC_ALC_LEVEL__12_5dB  = 0x1e5a,
    INNER_CODEC_ALC_LEVEL__13dB  = 0x2026,
    INNER_CODEC_ALC_LEVEL__13_5dB  = 0x1b0d,
    INNER_CODEC_ALC_LEVEL__14dB  = 0x1989,
    INNER_CODEC_ALC_LEVEL__14_5dB  = 0x181c,
    INNER_CODEC_ALC_LEVEL__15dB  = 0x16c2,
    INNER_CODEC_ALC_LEVEL__15_5dB  = 0x157c,
    INNER_CODEC_ALC_LEVEL__16dB  = 0x1449,
    INNER_CODEC_ALC_LEVEL__16_5dB  = 0x1326,
    INNER_CODEC_ALC_LEVEL__17dB  = 0x1214,
    INNER_CODEC_ALC_LEVEL__17_5dB  = 0x1111,
    INNER_CODEC_ALC_LEVEL__18dB  = 0x101d,
    INNER_CODEC_ALC_LEVEL__18_5dB  = 0x0f36,
    INNER_CODEC_ALC_LEVEL__19dB  = 0x0e5c,
    INNER_CODEC_ALC_LEVEL__19_5dB  = 0x0d8e,
}inner_codec_alc_level_t;


/**
 * @brief inner CODEC ADC configuration
 * 
 */
typedef struct 
{
    //!ADC L input mode selection
    inner_codec_input_mode_t   codec_adc_input_mode_l;
    //!ADC R input mode selection
    inner_codec_input_mode_t   codec_adc_input_mode_r;
    //!MIC L gain setting
    inner_codec_mic_amplify_t  codec_adc_mic_amp_l;
    //!MIC R gain setting
    inner_codec_mic_amplify_t  codec_adc_mic_amp_r;
    //!When ALC is not enabled, the fixed gain of PGA L
    float pga_gain_l;
    //!When ALC is not enabled, the fixed gain of PGA R
    float pga_gain_r;
    //!Left channel digital gain
    float dig_gain_l;
    //!Right channel digital gain
    float dig_gain_r;
}inner_codec_adc_config_t;


/**
 * @brief inner CODEC ALC sets structure type
 * 
 */
typedef struct 
{
    //!ALC hold time setting
    inner_codec_alc_hold_time_t holdtime;
    //!ALC decay time setting
    inner_codec_alc_decay_time_t decaytime;
    //!ALC attack time setting
    inner_codec_alc_attack_time_t attacktime;
    //!ALC sets the upper limit setting of PGA
    inner_codec_alc_pga_max_gain_t max_pga_gain;
    //!ALC sets the lower limit setting of PGA
    inner_codec_alc_pga_min_gain_t min_pga_gain;
    //!ALC sample rate setting
    inner_codec_samplerate_t  samplerate;
    //!ALC mode setting
    inner_codec_alc_mode_t alcmode;
    //!When ALC is not enabled, PGA gain setting
    float pga_gain;
    //!ALC max level setting
    inner_codec_alc_level_t max_level;
    //!ALC min level setting
    inner_codec_alc_level_t min_level;
}inner_codec_alc_config_t;



/**
 * @brief inner CODEC ALC channel selection
 * 
 */
typedef enum
{
    //!ALC left channel
    INNER_CODEC_ALC_CHA_R_ONLY = 0,
    //!ALC right channel
    INNER_CODEC_ALC_CHA_L_ONLY,
    //!ALC two channels
    INNER_CODEC_ALC_CHA_STEREO_ONLY,
    //!ALC off
    INNER_CODEC_ALC_CHA_NONE,
}inner_codec_alc_cha_sel_t;


/**
 * @brief inner CODEC simple version ALC configuration
 * 
 */
typedef struct 
{
    //!ALC sets PGA gain upper limit setting
    inner_codec_alc_pga_max_gain_t alc_maxgain;    
    //!ALC sets PGA gain lower limit setting
    inner_codec_alc_pga_min_gain_t alc_mingain;   
    //!ALC max level setting
    inner_codec_alc_level_t max_level;   
    //!ALC min level setting
    inner_codec_alc_level_t min_level;
	//!ALC ALC sampling rate setting
    inner_codec_samplerate_t sample_rate;
    //!Use the ALC of CI13LC to control the inner CODEC or use its own ALC control?
    inner_cedoc_gate_t use_ci13lc_alc;
    //!ALC switch
    inner_cedoc_gate_t alc_gate;
    //!ALC attack time setting
    inner_codec_alc_attack_time_t attack_time;
    //!ALC decay time setting
    inner_codec_alc_decay_time_t decay_time;
    //!ALC hold time setting
    inner_codec_alc_hold_time_t hold_time;
    //!noise gate switch
    inner_cedoc_gate_t noise_gate;
    //!Overhead protection switch
    inner_cedoc_gate_t fast_decrece_87_5;
    //!Zero crossing detection switch
    inner_cedoc_gate_t zero_cross;
    //!noise threshold
    inner_codec_noise_gate_threshold_t noise_gate_threshold;
    //!Basic digital gain
    uint16_t digt_gain;
}inner_codec_alc_use_config_t;


typedef enum
{
    INNER_CODEC_MIC_BIAS_1_0 = 0,//1.0 * (AVDD/2)
    INNER_CODEC_MIC_BIAS_1_1 = 1,//1.1 * (AVDD/2)
    INNER_CODEC_MIC_BIAS_1_2 = 2,//1.2 * (AVDD/2)
    INNER_CODEC_MIC_BIAS_1_3 = 3,//1.3 * (AVDD/2)
    INNER_CODEC_MIC_BIAS_1_4 = 4,//1.4 * (AVDD/2)
    INNER_CODEC_MIC_BIAS_1_5 = 5,//1.5 * (AVDD/2)
    INNER_CODEC_MIC_BIAS_1_6 = 6,//1.6 * (AVDD/2)
    INNER_CODEC_MIC_BIAS_1_7 = 7,//1.7 * (AVDD/2)
}inner_codec_micbias_t;

typedef enum
{
    INNER_CODEC_VCM_VOL_0_5   = 0, //0.5 AVDD at 0000
    INNER_CODEC_VCM_VOL_0_516 = 1, //0.516 AVDD at 0000
    INNER_CODEC_VCM_VOL_0_533 = 3, //At 0000, 0.533 AVDD, generally use this
    INNER_CODEC_VCM_VOL_0_55  = 7, //0.55 AVDD at 0000
    INNER_CODEC_VCM_VOL_0_57  = 15,//0.57 AVDD at 0000
}inner_codec_vcm_vol_t;


void inner_codec_up_ibas_adc(void);
void inner_codec_up_ibas_dac(void);
void inner_codec_reset(void);
void inner_codec_power_up(inner_codec_current_t current);
void inner_codec_power_off(void);
void inner_codec_hp_filter_config(inner_cedoc_gate_t gate,inner_codec_highpass_cut_off_t Hz);
void inner_codec_adc_enable(inner_codec_adc_config_t *ADC_Config);
void inner_codec_adc_disable(inner_codec_cha_sel_t cha, inner_cedoc_gate_t EN);
void inner_codec_dac_enable(bool is_first_enable);
void inner_codec_dac_disable(void);
void inner_codec_alc_disable(inner_codec_cha_sel_t cha);
void inner_codec_adc_mode_set(inner_codec_mode_t mode,inner_codec_frame_1_2len_t frame_Len,
                        inner_codec_valid_word_len_t word_len,inner_codec_i2s_data_famat_t data_fram);
void inner_codec_dac_mode_set(inner_codec_mode_t mode,inner_codec_frame_1_2len_t frame_Len,
                        inner_codec_valid_word_len_t word_len,inner_codec_i2s_data_famat_t data_fram);
void inner_codec_left_alc_pro_mode_config(inner_codec_alc_config_t* ALC_Type);
void inner_codec_right_alc_pro_mode_config(inner_codec_alc_config_t* ALC_Type);
void inner_codec_left_alc_enable(inner_cedoc_gate_t gate,inner_codec_use_alc_control_pgagain_t is_alc_ctr_pga);
void inner_codec_right_alc_enable(inner_cedoc_gate_t gate,inner_codec_use_alc_control_pgagain_t is_alc_ctr_pga);
void print_codec_reg(void);
void inner_codec_vcm_avdd(inner_codec_vcm_vol_t vol);
#endif


/**
 * @}
 */


#ifdef __cplusplus
}
#endif

#endif
/***************** (C) COPYRIGHT Chipintelli Technology Co., Ltd. *****END OF FILE****/

