/**
 * @file es8388.h
 * @brief 
 * @version 0.1
 * @date 2019-03-28
 * 
 * @copyright Copyright (c) 2019  Chipintelli Technology Co., Ltd.
 * 
 */


#ifndef __ES8388_H
#define __ES8388_H

#include <stdint.h>
#include "ci_system.h"


/**
 * @ingroup third_device_driver
 * @defgroup es8388 es8388
 * @brief es8388driver
 */

#ifdef __cplusplus
 extern "C" {
#endif

/**
 * @addtogroup es8388
 * @{
 */

/**
 * @brief 8388 channel selection
 * 
 */
typedef enum
{
    //!right channel
    ES8388_CHA_RIGHT = 0,
    //!left channel
    ES8388_CHA_LEFT = 1,
    //!Binaural
    ES8388_CHA_STEREO = 2,
}es8388_cha_sel_t;


/**
 * @brief 8388 master-slave mode setting
 * 
 */
typedef enum
{
    //!8388 do slave mode
    ES8388_MODE_SLAVE = 0,
    //!8388 calls the shots mode
    ES8388_MODE_MASTER = 1,
}es8388_mode_sel_t;


/**
 * @brief 8388 data width setting
 * 
 */
typedef enum
{
    //!8388 ADC data width is 24bit
    ES8388_ADC_DATA_LEN_24BIT =(0x0<<2),
    //!8388 ADC data width is 20bit
    ES8388_ADC_DATA_LEN_20BIT =(0x1<<2),
    //!8388 ADC data width is 18bit
    ES8388_ADC_DATA_LEN_18BIT =(0x2<<2),
    //!8388 ADC data width is 16bit
    ES8388_ADC_DATA_LEN_16BIT =(0x3<<2),
    //!8388 ADC data width is 32bit
    ES8388_ADC_DATA_LEN_32BIT =(0x4<<2),
}es8388_adc_data_len_t;


/**
 * @brief 8388 data format setting
 * 
 */
typedef enum
{
    //!8388 ADC data format is standard IIS format
    ES8388_ADC_DATA_FORMAT_I2S           =(0x0<<0),
    //!8388 ADC data format is left-justified format
    ES8388_ADC_DATA_FORMAT_LEFT_JUSTIFY  =(0x1<<0),
    //!8388 ADC data format is right-aligned format
    ES8388_ADC_DATA_FORMAT_RIGHT_JUSTIFY =(0x2<<0),
    //!8388 ADC data format is PCM format
    ES8388_ADC_DATA_FORMAT_PCM_JUSTIFY   =(0x3<<0),
}es8388_adc_data_format_t;


/**
 * @brief 8388 ADC input channal selected structure
 * 
 */
typedef struct 
{
    //!ADC left channel input mode selection
    uint8_t l_input_single_sel;
    //!ADC right channel input mode selection
    uint8_t r_input_single_sel;
    uint8_t ds_sel;  //
    uint8_t dsr;  //
    uint8_t dsl;  //
    uint8_t monomix;
    uint8_t tri;
}es8388_input_cha_t;   


/**
 * @brief 8388 ALC adjustment upper limit
 * 
 */
typedef enum
{
    //!The upper limit of 8388 ALC adjustment gain is -6.5dB
    ES8388_ALC_MAXGAIN__6_5dB = (0<<3),
    //!The upper limit of 8388 ALC adjustment gain is -0.5dB
    ES8388_ALC_MAXGAIN__0_5dB = (1<<3),
    //!8388 ALC adjustment gain upper limit is 5.5dB
    ES8388_ALC_MAXGAIN_5_5dB =  (2<<3),
    //!8388 ALC adjustment gain upper limit is 11.5dB
    ES8388_ALC_MAXGAIN_11_5dB = (3<<3),
    //!8388 ALC adjustment gain upper limit is 17.5dB
    ES8388_ALC_MAXGAIN_17_5dB = (4<<3),
    //!8388 ALC adjustment gain upper limit is 23.5dB
    ES8388_ALC_MAXGAIN_23_5dB = (5<<3),
    //!8388 ALC adjustment gain upper limit is 29.5dB
    ES8388_ALC_MAXGAIN_29_5dB = (6<<3),
    //!8388 ALC adjustment gain upper limit is 35.5dB
    ES8388_ALC_MAXGAIN_35_5dB = (7<<3), 
}es8388_alc_maxgain_t;//ALC maximum gain adjustment upper limit


/**
 * @brief 8388 ALC adjustment lower limit
 * 
 */
typedef enum
{
    //!The lower limit of 8388 ALC adjustment gain is -12dB
    ES8388_ALC_MINGAIN__12dB =  (0<<0),
    //!The lower limit of 8388 ALC adjustment gain is -6dB
    ES8388_ALC_MINGAIN__6dB =   (1<<0),
    //!8388 ALC adjustment gain lower limit is 0dB
    ES8388_ALC_MINGAIN_0dB =    (2<<0),
    //!8388 ALC adjustment gain lower limit is 6dB
    ES8388_ALC_MINGAIN_6dB =    (3<<0),
    //!8388 ALC adjustment gain lower limit is 12dB
    ES8388_ALC_MINGAIN_12dB =   (4<<0),
    //!The lower limit of 8388 ALC adjustment gain is 18dB
    ES8388_ALC_MINGAIN_18dB =   (5<<0),
    //!8388 ALC adjustment gain lower limit is 24dB
    ES8388_ALC_MINGAIN_24dB =   (6<<0),
    //!8388 ALC adjustment gain lower limit is 30dB
    ES8388_ALC_MINGAIN_30dB =   (7<<0),
}es8388_alc_mingain_t;//ALC minimum gain adjustment lower limit


/**
 * @brief 8388 ALC target amplitude (in dB)
 * 
 */
typedef enum
{
    //!Target amplitude:-16.5dB
    ES8388_ALC_LEVEL__16_5dB = (0<<4),
    //!Target amplitude:-15dB
    ES8388_ALC_LEVEL__15dB   = (1<<4),
    //!Target amplitude:-13.5dB
    ES8388_ALC_LEVEL__13_5dB = (2<<4),
    //!Target amplitude:-12dB
    ES8388_ALC_LEVEL__12dB   = (3<<4),
    //!Target amplitude: -10.5dB
    ES8388_ALC_LEVEL__10_5dB = (4<<4),
    //!Target amplitude: -9dB
    ES8388_ALC_LEVEL__9dB    = (5<<4),
    //!Target amplitude: -7.5dB
    ES8388_ALC_LEVEL__7_5dB  = (6<<4),
    //!Target amplitude: -6dB
    ES8388_ALC_LEVEL__6dB    = (7<<4),
    //!Target amplitude: -4.5dB
    ES8388_ALC_LEVEL__4_5dB  = (8<<4),
    //!Target amplitude:-3dB
    ES8388_ALC_LEVEL__3dB    = (9<<4),
    //!Target amplitude:-1.5dB
    ES8388_ALC_LEVEL__1_5dB  = (10<<4),
}es8388_alc_level_t;//ALC adjusts the target amplitude of the sound


/**
 * @brief 8388 ALC channel selection
 * 
 */
typedef enum
{
    //!8388 ALC closed
    ES8388_ALC_OFF      = (0<<6),
    //!8388 ALC only opens the right channel
    ES8388_ALC_R_ONLY   = (1<<6),
    //!8388 ALC only opens the left channel
    ES8388_ALC_L_ONLY   = (2<<6),
    //!8388 ALC opens dual channels
    ES8388_ALC_STEREO   = (3<<6),
}es8388_alc_cha_gate_t;


/**
 * @brief 8388 ALC configuration
 * 
 */
typedef struct 
{
    //!8388 ALC maximum gain setting
    es8388_alc_maxgain_t alc_maxgain;    
    //!8388 ALC minimum gain setting
    es8388_alc_mingain_t alc_mingain;    
    //!8388 ALC target amplitude setting
    es8388_alc_level_t alc_level;      
}es8388_alc_config_t;


typedef enum
{
    ES8388_NUM1 = 1,
    ES8388_NUM2 = 2,
    ES8388_NUM3 = 3,
}es8388_num_sel_t;


/**
 * @brief 8388 MIC gain
 * 
 */
typedef enum
{
    //!8388 MIC gain 0dB
    ES8388_MICAMP_0dB = 0,
    //!8388 MIC gain 3dB
    ES8388_MICAMP_3dB,
    //!8388 MIC gain 6dB
    ES8388_MICAMP_6dB,
    //!8388 MIC gain 9dB
    ES8388_MICAMP_9dB,
    //!8388 MIC gain 12dB
    ES8388_MICAMP_12dB,
    //!8388 MIC gain 15dB
    ES8388_MICAMP_15dB,
    //!8388 MIC gain 18dB
    ES8388_MICAMP_18dB,
    //!8388 MIC gain 21dB
    ES8388_MICAMP_21dB,
    //!8388 MIC gain 24dB
    ES8388_MICAMP_24dB,
    //!8388 MIC gain 27dB
    ES8388_MICAMP_27dB,
    //!8388 MIC gain 30dB
    ES8388_MICAMP_30dB,
    //!8388 MIC gain 33dB
    ES8388_MICAMP_33dB,
}es8388_mic_amp_t;


/**
 * @brief 8388 ADC data polarity selection, the phase of ENABLE and DISABLE data is 180 degrees different
 * 
 */
typedef enum
{
    //!The phase of data collected by 8388 ADC remains unchanged.
    ES8388_ADC_INV_DISABLE = 0,
    //!The phase of data collected by 8388 ADC is adjusted 180 degrees
    ES8388_ADC_INV_ENABLE = 1,
}es8388_adc_inv_sel_t;


/**
 * @brief 8388 DAC data width
 * 
 */
typedef enum
{
    //!8388 DAC data width 24bit
    ES8388_DAC_DATA_LEN_24BIT = (0x0<<3),
    //!8388 DAC data width 20bit
    ES8388_DAC_DATA_LEN_20BIT = (0x1<<3),
    //!8388 DAC data width 18bit
    ES8388_DAC_DATA_LEN_18BIT = (0x2<<3),
    //!8388 DAC data width 16bit
    ES8388_DAC_DATA_LEN_16BIT = (0x3<<3),
    //!8388 DAC data width 32bit
    ES8388_DAC_DATA_LEN_32BIT = (0x4<<3),
}es8388_dac_data_len_t;


/**
 * @brief 8388 DAC data format
 * 
 */
typedef enum
{
    //!8388 DAC data format is standard IIS format
    ES8388_DAC_DATA_FORMAT_I2S           =(0x0<<1),
    //!8388 DAC data format is left justified
    ES8388_DAC_DATA_FORMAT_LEFT_JUSTIFY  =(0x1<<1),
    //!8388 DAC data format is right justified
    ES8388_DAC_DATA_FORMAT_RIGHT_JUSTIFY =(0x2<<1),
    //!8388 DAC data format is PCM format
    ES8388_DAC_DATA_FORMAT_PCM_JUSTIFY   =(0x3<<1),
}es8388_dac_data_format_t;

//ADC
int32_t ES8388_ADC_data_format_set(es8388_num_sel_t num_8388,es8388_adc_data_len_t data_length,es8388_adc_data_format_t data_format);
int32_t ES8388_ADC_mic_amplify_set(es8388_num_sel_t num_8388,es8388_mic_amp_t l_amp,es8388_mic_amp_t r_amp);
int32_t ES8388_ALC_config(es8388_num_sel_t num_8388,es8388_alc_config_t* ALC_Type,es8388_alc_cha_gate_t ALC_gate);
int32_t ES8388_ADC_invl_config(es8388_num_sel_t num_8388,es8388_adc_inv_sel_t gate_l,es8388_adc_inv_sel_t gate_r);
void ES8388_aec_setting(es8388_num_sel_t num_8388);
void ES8388_alc_gate(es8388_num_sel_t num_8388,es8388_alc_cha_gate_t ALC_gate);
void ES8388_alc_max_gain_set(es8388_num_sel_t num_8388,es8388_alc_maxgain_t max_gain);

//DAC
int32_t ES8388_DAC_data_format_set(es8388_num_sel_t num_8388,es8388_dac_data_len_t data_length,es8388_dac_data_format_t data_format);
int32_t ES8388_dac_vol_set(es8388_num_sel_t num_8388,int32_t l1vol,int32_t r1vol,int32_t l2vol,int32_t r2vol);
void ES8388_DAC_mute(es8388_num_sel_t num_8388,FunctionalState cmd);
void ES8388_DAC_power(es8388_num_sel_t num_8388,es8388_cha_sel_t cha,FunctionalState cmd);

//ALL
int32_t ES8388_play_init(es8388_num_sel_t es8388_num);



#ifdef __cplusplus
}
#endif

/**
 * @}
 */

#endif
/***************** (C) COPYRIGHT Chipintelli Technology Co., Ltd. *****END OF FILE****/

