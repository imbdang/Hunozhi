/**
 * @file board.c
 * @brief Board level configuration support code
 * @version 1.0.0
 * @date 2021-05-13
 *
 * @copyright Copyright (c) 2019  Chipintelli Technology Co., Ltd.
 *
 */

#include <string.h>
#include "ci_core_misc.h"
#include "codec_manager.h"
#include "ci_dpmu.h"
#include "ci_gpio.h"
#include "simple_mp3_player.h"
#include "board.h"
#include "ci_assert.h"


/**
* @brief Pin multiplexing configured as UART function
*
* @param UARTx UART group: UART0, UART1
*/
__WEAK void pad_config_for_uart(UART_TypeDef *UARTx)
{
    if (UARTx == UART0)
    {
#if UART0_PIN_EN
        dpmu_set_io_reuse(UART0_TX_PIN, UART0_TX_PIN_REUSE);
	    dpmu_set_io_reuse(UART0_RX_PIN, UART0_RX_PIN_REUSE);
        dpmu_set_io_open_drain(UART0_TX_PIN, UART0_OPEN_DRAIN_EN);
        #if (UART0_OPEN_DRAIN_EN)
        dpmu_set_io_pull(UART0_TX_PIN, DPMU_IO_PULL_DISABLE);  //RX turns off pull-up, uses external pull-up
        dpmu_set_io_pull(UART0_RX_PIN, DPMU_IO_PULL_DISABLE);  //RX turns off pull-up, uses external pull-up
        #else
        dpmu_set_io_pull(UART0_TX_PIN, UART0_TX_PULL);  //RX closes pull-up
        dpmu_set_io_pull(UART0_RX_PIN, UART0_RX_PULL);  //RX needs to turn on the pull-up
        #endif
#endif
    }
    else if (UARTx == UART1)
    {
#if UART1_PIN_EN
        dpmu_set_io_reuse(UART1_TX_PIN, UART1_TX_PIN_REUSE);
	    dpmu_set_io_reuse(UART1_RX_PIN, UART1_RX_PIN_REUSE);
        dpmu_set_io_open_drain(UART1_TX_PIN, UART1_OPEN_DRAIN_EN);
        #if (UART1_OPEN_DRAIN_EN)
        dpmu_set_io_pull(UART1_TX_PIN, DPMU_IO_PULL_DISABLE);  //RX turns off pull-up, uses external pull-up
        dpmu_set_io_pull(UART1_RX_PIN, DPMU_IO_PULL_DISABLE);  //RX turns off pull-up, uses external pull-up
        #else
        dpmu_set_io_pull(UART1_TX_PIN, UART1_TX_PULL);  //RX closes pull-up
        dpmu_set_io_pull(UART1_RX_PIN, UART1_RX_PULL);  //RX needs to turn on the pull-up
        #endif
#endif
    }
    else if (UARTx == UART2)
    {
#if UART2_PIN_EN
        dpmu_set_io_reuse(UART2_TX_PIN, UART2_TX_PIN_REUSE);
	    dpmu_set_io_reuse(UART2_RX_PIN, UART2_RX_PIN_REUSE);
        dpmu_set_io_open_drain(UART2_TX_PIN, UART2_OPEN_DRAIN_EN);
        #if (UART2_OPEN_DRAIN_EN)
        dpmu_set_io_pull(UART2_TX_PIN, DPMU_IO_PULL_DISABLE);  //RX turns off pull-up, uses external pull-up
        dpmu_set_io_pull(UART2_RX_PIN, DPMU_IO_PULL_DISABLE);  //RX turns off pull-up, uses external pull-up
        #else
        dpmu_set_io_pull(UART2_TX_PIN, UART2_TX_PULL);  //RX closes pull-up
        dpmu_set_io_pull(UART2_RX_PIN, UART2_RX_PULL);  //RX needs to turn on the pull-up
        #endif
#endif
    }
}

/**
 * @brief Pin multiplexing configured as IIS function
 *
 */
__WEAK void pad_config_for_iis(void)
{
#if USE_IIS1_OUT_PRE_RSLT_AUDIO
#if EXT_IIS_PIN_EN
	dpmu_set_io_reuse(EXT_IIS_SDI_PIN         ,EXT_IIS_SDI_PIN_REUSE   );
    dpmu_set_io_reuse(EXT_IIS_LRCLK_PIN       ,EXT_IIS_LRCLK_PIN_REUSE );
    dpmu_set_io_reuse(EXT_IIS_SDO_PIN         ,EXT_IIS_SDO_PIN_REUSE   );
    dpmu_set_io_reuse(EXT_IIS_SCLK_PIN        ,EXT_IIS_SCLK_PIN_REUSE  );
    dpmu_set_io_reuse(EXT_IIS_MCLK_PIN        ,EXT_IIS_MCLK_PIN_REUSE  );
#endif
#endif
}

/**
 * @brief Pin multiplexing configured as IIC function
 *
 */
__WEAK void pad_config_for_i2c(void)
{
#if IIC0_PIN_EN
    dpmu_set_io_reuse(IIC0_SDA_PIN, THIRD_FUNCTION);
    dpmu_set_io_reuse(IIC0_SCL_PIN, THIRD_FUNCTION);
#endif
}

int g_pa_pin_valid_level;        //Record the effective level of the power amplifier enable control pin 1: high level, 0: low level

/**
 * @brief Turn on the power amplifier
 *
 */
__WEAK void power_amplifier_on(void)
{
#if AMP_MUTE_PIN_EN
#if AMP_MUTE_LEVEL_AUTO_DET 
    gpio_set_output_level_single(AMP_MUTE_GPIO_PORT, AMP_MUTE_GPIO_PIN, g_pa_pin_valid_level);
#else
    gpio_set_output_level_single(AMP_MUTE_GPIO_PORT, AMP_MUTE_GPIO_PIN, (1-AMP_MUTE_PIN_MUTE_LEVEL));
#endif
#endif
}

/**
 * @brief Turn off power amplifier enable
 *
 */
__WEAK void power_amplifier_off(void)
{
#if AMP_MUTE_PIN_EN
#if AMP_MUTE_LEVEL_AUTO_DET 
    gpio_set_output_level_single(AMP_MUTE_GPIO_PORT, AMP_MUTE_GPIO_PIN, (1-g_pa_pin_valid_level));
#else
    gpio_set_output_level_single(AMP_MUTE_GPIO_PORT, AMP_MUTE_GPIO_PIN, AMP_MUTE_PIN_MUTE_LEVEL);
#endif
#endif
}

/**
 * @brief Pin multiplexing is configured as GPIO, used to control the power amplifier enable
 *
 */
__WEAK void pad_config_for_power_amplifier(void)
{
#if AMP_MUTE_PIN_EN
    scu_set_device_gate(AMP_MUTE_GPIO_PORT, ENABLE);

    dpmu_set_io_direction(AMP_MUTE_PIN, DPMU_IO_DIRECTION_INPUT);
    dpmu_set_io_pull(AMP_MUTE_PIN, AMP_MUTE_PIN_PULL);
	dpmu_set_io_reuse(AMP_MUTE_PIN, AMP_MUTE_PIN_REUSE);
    gpio_set_input_mode(AMP_MUTE_GPIO_PORT, AMP_MUTE_GPIO_PIN);
    uint8_t pa_default_level = gpio_get_input_level(AMP_MUTE_GPIO_PORT, AMP_MUTE_GPIO_PIN);
    dpmu_set_io_direction(AMP_MUTE_PIN, DPMU_IO_DIRECTION_OUTPUT);
    gpio_set_output_mode(AMP_MUTE_GPIO_PORT, AMP_MUTE_GPIO_PIN);

#if AMP_MUTE_LEVEL_AUTO_DET 
    if(pa_default_level == 0)
    {
       //If the PA pin is pulled down, the effective level of PA is high level.
       g_pa_pin_valid_level = 1;
    }
    else
    {
       g_pa_pin_valid_level = 0;
    }
#else
    gpio_set_output_level_single(AMP_MUTE_GPIO_PORT, AMP_MUTE_GPIO_PIN, AMP_MUTE_PIN_MUTE_LEVEL);
#endif

#if (PLAYER_CONTROL_PA) 
    power_amplifier_off();
#else
    power_amplifier_on();
#endif
#endif
}

/**
 * @brief 1. Choose crystal oscillator as clock source or RC as clock source
 * 
 */
__WEAK void board_clk_source_set(void)
{   
    dpmu_unlock_cfg_config();
    #if USE_EXTERNAL_CRYSTAL_OSC
    dpmu_set_src_source(DPMU_SRC_USE_OUTSIDE_OSC);
    #else
    dpmu_set_src_source(DPMU_SRC_USE_INNER_RC);
    #endif
    dpmu_lock_cfg_config();
}

/******************************Default CODEC configuration for voice pickup and broadcast*******************************/
/**
 * @brief Configuration parameter table
 *
 */
static const cm_codec_hw_info_t host_mic_hw_info = 
{
    #if AUDIO_PLAYER_ENABLE
    .IICx = IIC_NULL,
    .output_iis.IISx = IIS1,
    .output_iis.iis_mode_sel = IIS_MASTER,//IIS_SLAVE,//IIS_MASTER,
    .output_iis.over_sample = IIS_MCLK_FS_256,
    #if !INNER_CODEC_AUDIO_IN_USE_RESAMPLE
    .output_iis.clk_source = IIS_SRC_SOURCE_IPCORE,//AUDIO_PLAY_CLK_SOURCE_OSC_OR_INEER_RC,
    #else
    .output_iis.clk_source = IIS_SRC_SOURCE_IPCORE,//AUDIO_PLAY_CLK_SOURCE_IPCORE,
    #endif
    .output_iis.mclk_out_en = IIS_MCLK_OUT,
    .output_iis.iis_data_format = IIS_DF_IIS,
    .output_iis.sck_lrck_ratio = IIS_SCK_LRCK_64,
    .output_iis.tx_cha = IIS_TX_CHANNAL_TX0,
    .output_iis.scklrck_out_en = IIS_SCKLRCK_MODENULL,
    #endif

    .input_iis.IISx = IIS1,
    .input_iis.iis_mode_sel = IIS_MASTER,
    .input_iis.over_sample = IIS_MCLK_FS_256,
    #if !INNER_CODEC_AUDIO_IN_USE_RESAMPLE
    .input_iis.clk_source = IIS_SRC_SOURCE_IPCORE,//AUDIO_PLAY_CLK_SOURCE_OSC_OR_INEER_RC,
    #else
    .input_iis.clk_source = IIS_SRC_SOURCE_IPCORE,//AUDIO_PLAY_CLK_SOURCE_IPCORE,
    #endif
    .input_iis.mclk_out_en = IIS_MCLK_OUT,
    .input_iis.iis_data_format = IIS_DF_IIS,
    .input_iis.sck_lrck_ratio = IIS_SCK_LRCK_64,
    .input_iis.rx_cha = IIS_RX_CHANNAL_RX0,
    .input_iis.outside_mclk_fre = 0,
    .input_iis.scklrck_out_en = IIS_SCKLRCK_MODENULL,//IIS_SCKLRCK_OUT,

#if (MIC_DIFF_SINGLE == 0)
    .codec_gain.codec_adc_input_mode_l = INNER_CODEC_INPUT_MODE_DIFF,
#else
    .codec_gain.codec_adc_input_mode_l = INNER_CODEC_INPUT_MODE_SINGGLE_ENDED,
#endif
    #if USE_AEC_MODULE
    .codec_gain.codec_adc_input_mode_r = INNER_CODEC_INPUT_MODE_SINGGLE_ENDED,
    #else
    .codec_gain.codec_adc_input_mode_r = INNER_CODEC_INPUT_MODE_DIFF,
    #endif
    .codec_gain.codec_adc_mic_amp_l = INNER_CODEC_MIC_AMP_12dB,
    .codec_gain.codec_adc_mic_amp_r = INNER_CODEC_MIC_AMP_12dB,
    .codec_gain.pga_gain_l = 28.5f,
    .codec_gain.pga_gain_r = 28.5f,
#if (MIC_DIFF_SINGLE == 0)
    .codec_gain.dig_gain_l = 2.0f,//Digital gain configuration, add/subtract 1 to the value, add/subtract 1dB to the digital gain
    .codec_gain.dig_gain_r = 2.0f,
#else
    .codec_gain.dig_gain_l = 7.0f,//Digital gain configuration, add/subtract 1 to the value, add/subtract 1dB to the digital gain
    .codec_gain.dig_gain_r = 7.0f,
#endif
    .codec_if = 
    {
        .codec_init = icodec_init,
        .codec_config = icodec_config,
        .codec_start = icodec_start,
        .codec_stop = icodec_stop,
        .codec_ioctl = icodec_ioctl,
    }
}; 

/**
 * @brief Broadcast configuration parameter table
 *
 */
static const audio_format_info_t audio_format_info = 
{
    .samprate = 16000,
    .nChans = 2,
    .out_min_size = 1152,
};

/**
 * @brief Recording configuration parameter table
 *
 */
static const cm_sound_info_t host_mic_sound_info = {
    #if INNER_CODEC_AUDIO_IN_USE_RESAMPLE
    .sample_rate = 32000,
    #else
    .sample_rate = 16000,
    #endif
    #if (2 == HOST_CODEC_CHA_NUM) //When using aec, you need to open dual channels mic and ref channels
    .channel_flag = 3,          //bit[0] = 1 selects the left channel, bit[1] = 1 selects the right channel, and can be combined with the OR operation
    #else
    .channel_flag = 1,          //bit[0] = 1 selects the left channel, bit[1] = 1 selects the right channel, and can be combined with the OR operation
    #endif

    .sample_depth = IIS_DW_16BIT,
};

/**
 * @brief Recording codec registration
 *
 */
__WEAK void audio_in_codec_registe()
{
    /*You should also add codec power up operation*/
    cm_reg_codec(HOST_MIC_RECORD_CODEC_ID, (cm_codec_hw_info_t*)&host_mic_hw_info);

    uint32_t block_size = 0;
    uint8_t resample_block_double = 1;
    
    #if INNER_CODEC_AUDIO_IN_USE_RESAMPLE
    resample_block_double = 2;
    #endif

    if(3 == host_mic_sound_info.channel_flag)
    {
        block_size = AUDIO_CAP_POINT_NUM_PER_FRM * sizeof(int16_t) * resample_block_double * 2;/*dual channel*/
    }
    else
    {
        block_size = AUDIO_CAP_POINT_NUM_PER_FRM * sizeof(int16_t) * resample_block_double;/*dual channel*/
    }
    //Configure recording PCM buffer
    cm_pcm_buffer_info_t record_buffer_info_str;
    record_buffer_info_str.record_buffer_info.block_num = AUDIO_IN_BUFFER_NUM;
    record_buffer_info_str.record_buffer_info.block_size = block_size;//576;
    record_buffer_info_str.record_buffer_info.buffer_size = record_buffer_info_str.record_buffer_info.block_size * record_buffer_info_str.record_buffer_info.block_num;
    record_buffer_info_str.record_buffer_info.pcm_buffer = (void*)pvPortMalloc(record_buffer_info_str.record_buffer_info.buffer_size);
    cm_config_pcm_buffer(HOST_MIC_RECORD_CODEC_ID, CODEC_INPUT, &record_buffer_info_str);
    //Configure recording audio format
    cm_config_codec(HOST_MIC_RECORD_CODEC_ID, CODEC_INPUT, (cm_sound_info_t*)&host_mic_sound_info);

    #if 0/*Internal ADC probe mode*/
    scu_iis_pad_data_config(PAD_IIS_DATA_FROM_CODEC_ADC);
    #endif

    // #if ((CI_CHIP_TYPE == 13160) || (CI_CHIP_TYPE == 13161) || (CI_CHIP_TYPE == 13162))
    if (strncmp(TOSTRING(CI_CHIP_TYPE), "1316",4) == 0)
    {
        #if INNER_AUDIO_PA
        //Built-in power amplifier chip
        dpmu_set_io_pull(20,DPMU_IO_PULL_DISABLE);
        #else
        //The vcm of ssop16 uses an external one. The pc4 needs to turn off the pull-down and the codec configures the vcm voltage.
        dpmu_set_io_pull(29,DPMU_IO_PULL_DISABLE);
        inner_codec_vcm_avdd(INNER_CODEC_VCM_VOL_0_533);
        #endif
    }

    // #if ((CI_CHIP_TYPE == 13080) || (CI_CHIP_TYPE == 13081) || (CI_CHIP_TYPE == 13082))
    if (strncmp(TOSTRING(CI_CHIP_TYPE), "1308",4) == 0)
    {
        //The vcm of ssop8 uses the internal one, and pc0 needs to turn off the pull-down
        dpmu_set_io_pull(20,DPMU_IO_PULL_DISABLE);
        //New package of ssop8, when mic and pc1 are connected together, the pull-down needs to be turned off
        dpmu_set_io_pull(26,DPMU_IO_PULL_DISABLE);
    }
    
    pad_config_for_power_amplifier();
}   


/*******************************CODEC configuration for voice preprocessing output*******************************/
/**
 * @brief Voice preprocessing codec configuration parameter table
 *
 */
static const cm_codec_hw_info_t audio_pre_tslt_out_info = 
{
    .IICx = IIC_NULL,
    .output_iis.IISx = IIS0,
    .output_iis.iis_mode_sel = IIS_MASTER,
    .output_iis.over_sample = IIS_MCLK_FS_256,
    #if !INNER_CODEC_AUDIO_IN_USE_RESAMPLE
    .output_iis.clk_source = AUDIO_PLAY_CLK_SOURCE_IPCORE,//AUDIO_PLAY_CLK_SOURCE_OSC_OR_INEER_RC,
    #else
    .output_iis.clk_source = AUDIO_PLAY_CLK_SOURCE_IPCORE,//AUDIO_PLAY_CLK_SOURCE_IPCORE,
    #endif
    .output_iis.mclk_out_en = IIS_MCLK_OUT,
    .output_iis.iis_data_format = IIS_DF_IIS,
    .output_iis.sck_lrck_ratio = IIS_SCK_LRCK_64,
    .output_iis.tx_cha = IIS_TX_CHANNAL_TX0,
    .output_iis.scklrck_out_en = IIS_SCKLRCK_OUT,
}; 


    /**
 * @brief Voice preprocessing broadcast configuration parameter table
 *
 */
static const cm_sound_info_t pre_rslt_out_sound_info = 
{
    .sample_rate = 16000,
    .channel_flag = 3,
    .sample_depth = IIS_DW_16BIT,
};


/**
 * @brief Voice preprocessing uses CODEC initialization
 * 
 */
__WEAK void audio_pre_rslt_out_codec_init(void)
{
    uint16_t block_size = AUDIO_CAP_POINT_NUM_PER_FRM * 2 * sizeof(int16_t);

    cm_reg_codec(PLAY_PRE_AUDIO_CODEC_ID, (cm_codec_hw_info_t*)&audio_pre_tslt_out_info);

    cm_pcm_buffer_info_t pcm_buffer_info;
    pcm_buffer_info.play_buffer_info.block_num = 1;
    pcm_buffer_info.play_buffer_info.buffer_num = 6;
    pcm_buffer_info.play_buffer_info.block_size = block_size;
    pcm_buffer_info.play_buffer_info.buffer_size = pcm_buffer_info.play_buffer_info.block_size * pcm_buffer_info.play_buffer_info.block_num;
    pcm_buffer_info.play_buffer_info.pcm_buffer = pvPortMalloc(pcm_buffer_info.play_buffer_info.buffer_size * pcm_buffer_info.play_buffer_info.buffer_num);
    CI_ASSERT(pcm_buffer_info.play_buffer_info.pcm_buffer,"\n");
    cm_config_pcm_buffer(PLAY_PRE_AUDIO_CODEC_ID, CODEC_OUTPUT, &pcm_buffer_info);
    //Configure IIS playback audio format
    
    cm_config_codec(PLAY_PRE_AUDIO_CODEC_ID, CODEC_OUTPUT, (cm_sound_info_t*)&pre_rslt_out_sound_info);
}

