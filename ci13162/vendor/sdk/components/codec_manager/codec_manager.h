#ifndef __CODEC_MANAGER_H__
#define __CODEC_MANAGER_H__

#include "ci_system.h"
#include "ci_iis.h"
#include "ci_iic.h"
#include "ci_codec.h"


#define MAX_CODEC_NUM                   2


typedef struct codec_hw_info_str cm_codec_hw_info_t;

/**
 * @brief Oversampling rate of playback equipment
 * 
 */
typedef enum
{
	//!Oversampling rate 128
    AUDIO_PLAY_OVER_SAMPLE_128 = 128,
	//!Oversampling rate 192
    AUDIO_PLAY_OVER_SAMPLE_192 = 192,
	//!Oversampling rate 256
    AUDIO_PLAY_OVER_SAMPLE_256 = 256,
	//!Oversampling rate 384
    AUDIO_PLAY_OVER_SAMPLE_384 = 384,
}audio_play_card_over_sample_t;

//Clock source selection for playback equipment
typedef enum
{
    //IIS clock source is IPCORE
    AUDIO_PLAY_CLK_SOURCE_IPCORE = 0,
    //IIS clock source is EXT_OSC
    AUDIO_PLAY_CLK_SOURCE_EXT_OSC = 1,
    //IIS clock source is INTERNAL RC
    AUDIO_PLAY_CLK_SOURCE_INTER_RC = 2,
    //IIS clock source is PAD_IN
    AUDIO_PLAY_CLK_SOURCE_PAD_IN = 3,
    //IIS clock source is crystal oscillator or internal RC
    AUDIO_PLAY_CLK_SOURCE_OSC_OR_INEER_RC = 0xff,
}audio_play_card_clk_source_t;

typedef enum
{
    CM_IIS_TX,              /*!< IIS TX */
    CM_IIS_RX,              /*!< IIS RX */
}cm_iis_txrx_t;

typedef enum
{
    CODEC_INPUT,            /*!< Enter ADC */
    CODEC_OUTPUT,           /*!< Output DAC */
}io_direction_t;

typedef enum
{
    CM_IOCTRL_SET_DAC_GAIN,                     /*!< Set the output gain, param1: left channel gain, param2: right channel gain */
    CM_IOCTRL_SET_ADC_GAIN,                     /*!< Set input gain, param1: left channel gain, param2: right channel gain */
    CM_IOCTRL_ALC_ENABLE,                       /*!< Enable ALC, param1: ALC main switch (ENABLE=on, DISABLE=off); param2: Whether ALC controls PGA (ENABLE=control, DISABLE=do not control) */
    CM_IOCTRL_ALC_DISABLE,                      /*!< Turn off ALC, param1: ALC main switch (ENABLE=on, DISABLE=off); param2: Whether ALC controls PGA (ENABLE=control, DISABLE=no control) */
    CM_IOCTRL_DAC_ENABLE,                       /*!< Enable DAC, param1:0=left channel, 1=right channel; param2:ENABLE=on, DISABLE=off */
    CM_IOCTRL_MUTE,                             /*!< Enable mute, param1:0=left channel, 1=right channel; param2:ENABLE=on, DISABLE=off */
}cm_io_ctrl_cmd_t;


typedef enum
{
    CM_CHA_LEFT = 1,
    CM_CHA_RIGHT = 2,
    CM_CHA_TWO_CHA = 3,
}cm_cha_sel_t;

/**
 * @brief audio information structure
 */
typedef struct
{
    uint32_t sample_rate;                       /*!< sampling rate */    
    iis_data_width_t sample_depth;              /*!< Sampling depth, in bits */
    uint8_t channel_flag;                       /*!< Channel selection, bit[0] = 1 selects the left channel, bit[1] = 1 selects the right channel, you can use the OR operation to combine */
}cm_sound_info_t;


/**
 * @brief Audio buffer information structure
 */
typedef struct
{
    void * pcm_buffer;                          /*!<Total buffer, size is (buffer_size*buffer_num) */
    uint16_t block_size;                        /*!< BUFFER block size in bytes*/
    uint16_t buffer_size;                       /*!< BUFFER size in bytes*/
    uint8_t block_num;                          /*!< BUFFER block number */
    uint8_t buffer_num;                         /*!< BUFFER quantity */    
}cm_play_buffer_info_t;

/**
 * @brief Audio buffer information structure
 */
typedef struct
{
    void * pcm_buffer;                          /*!<Total buffer, size is (buffer_size*buffer_num) */    
    uint16_t buffer_size;                       /*!< BUFFER size in bytes*/
    uint16_t block_size;                        /*!< BUFFER block size in bytes*/
    uint8_t block_num;                          /*!< BUFFER block number */
}cm_record_buffer_info_t;


typedef union
{
    cm_play_buffer_info_t play_buffer_info;
    cm_record_buffer_info_t record_buffer_info;
}cm_pcm_buffer_info_t;


/**
 * @brief CODECOperation interface
 */
typedef struct
{
    int (*codec_init)(cm_codec_hw_info_t*);     /*!< CODEC initialization interface */
    int (*codec_config)(cm_sound_info_t * audio_info, io_direction_t io_dir); /*!<CODEC configuration interface can be configured repeatedly without initialization. */
    int (*codec_start)(io_direction_t);                /*!< CODEC startup interface */
    int (*codec_stop)(io_direction_t);                 /*!< CODEC stop interface */
    int (*codec_ioctl)(io_direction_t, uint32_t, uint32_t, uint32_t);  /*!< CODEC extended control interface */
}cm_codec_interface_t;


typedef struct
{
    iis_base_t IISx;                            /*!< points to the IIS base address used by CODEC */

    IIS_Mode_Sel_t iis_mode_sel;                /*!< refers to IIS working mode: master or slave */
    IIS_Mclk_Fs_t over_sample;                  /*!< Oversampling rate */
    IIS_Src_Source_t clk_source;                /*!< IIS clock source */
    IIS_Mclk_Mode_t mclk_out_en;                /*!<Whether mclk is output from PAD */
    iis_data_format_t iis_data_format;          /*!<IIS data alignment */
    IIS_Sck_Lrck_Wid_t sck_lrck_ratio;          /*!< Ratio of SCK to sampling rate */
    IIS_SckLrck_Mode_t scklrck_out_en;          /*!< Whether SCK/LRCK is output from PAD */
    uint32_t outside_mclk_fre;                  /*!< The clock frequency of MCLK sent from outside is only valid when using external MCLK as the IIS clock source. */
    union{
        iis_tx_channal_t tx_cha;                /*!<IIS send tx channel selection */
        iis_rx_channal_t rx_cha;                /*!<IIS receive rx channel selection */
    };
}cm_iis_info_t;


/**
 * @brief CODECRelated information structure
 */
typedef struct codec_hw_info_str
{
    iic_base_t IICx;                            /*!< IIC base address */
    cm_iis_info_t input_iis;                    /*!< Enter IIS related information */
    cm_iis_info_t output_iis;                   /*!< Output IIS related information */
    cm_codec_interface_t codec_if;              /*!<CODEC operation interface */
    inner_codec_adc_config_t codec_gain;            /*!< CODEC gain initial setting */
}cm_codec_hw_info_t;


extern void cm_init();

/**
 * @brief Register codec
 *
 * @param codec_index The index number registered by CODEC. When accessing other interfaces of codec_manager, use this index number to specify the CODEC to be operated.
 * @param codec_hw_info A structure that stores information related to the registered CODEC.
 * @note The index number cannot be greater than the maximum number that can be registered (MAX_CODEC_NUM), and the same index number cannot be registered repeatedly.
 * @return Whether the registration is successful, 0: success; other values: failure, the specified codec_index may be out of range, or has already been registered.
 */
extern int cm_reg_codec(int codec_index, cm_codec_hw_info_t * p_codec_hw_info);


/**
 * @brief Register the callback function of the specified CODEC for asynchronous calling. CODEC will call this function to communicate with the caller when a specific event occurs.
 * @param codec_index The index number registered by CODEC. When accessing other interfaces of codec_manager, use this index number to specify the CODEC to be operated.
 * @param callback_func CODEC event callback function.
 * @return Whether the registration is successful, 0: success; other values: failure, the specified codec_index may be out of range.
 */
extern int cm_register_codec_callback(int codec_index, void (*callback_func)(void));

extern int cm_config_pcm_buffer(int codec_index, io_direction_t io_dir, cm_pcm_buffer_info_t * pcm_buffer_info);

extern int cm_config_codec(int codec_index, io_direction_t io_dir, cm_sound_info_t * sound_info);

extern int cm_start_codec(int codec_index, io_direction_t io_dir);

extern int cm_stop_codec(int codec_index, io_direction_t io_dir);

extern int cm_read_codec(int codec_index, uint32_t * data_addr, uint32_t * data_size, uint32_t wait_tick);

extern int cm_write_codec(int codec_index, void * pcm_buffer,uint32_t wait_tick);

extern void cm_get_pcm_buffer(int codec_index,uint32_t* ret_buf,uint32_t wait_tick);

extern int cm_release_pcm_buffer(int codec_index, io_direction_t io_dir, void * pcm_buffer);

extern int cm_set_codec_dac_gain(int codec_index, cm_cha_sel_t cha, int gain);

extern int cm_set_codec_adc_gain(int codec_index, cm_cha_sel_t cha, int gain);

extern int cm_set_codec_alc(int codec_index, cm_cha_sel_t cha, FunctionalState alc_enable);

extern int cm_set_codec_dac_enable(int codec_index, int channel, FunctionalState en);

extern int cm_get_codec_empty_buffer_number(int codec_index, io_direction_t io_dir);

extern int cm_get_codec_busy_buffer_number(int codec_index, io_direction_t io_dir);

int cm_set_codec_mute(int codec_index, io_direction_t io_dir, int channel_flag, FunctionalState en);

extern int icodec_init(cm_codec_hw_info_t * codec_hw_info);
extern int icodec_start(io_direction_t io_dir);
extern int icodec_config(cm_sound_info_t * audio_info, io_direction_t io_dir);
extern int icodec_stop(io_direction_t io_dir);
extern int icodec_ioctl(io_direction_t io_dir, uint32_t param0, uint32_t param1, uint32_t param2);

#endif

