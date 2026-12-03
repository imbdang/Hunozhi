#ifndef __AUDIO_PRE_RSLT_OUT_H
#define __AUDIO_PRE_RSLT_OUT_H

#include "codec_manager.h"
#include "ci_gpio.h"
#include "ci_dpmu.h"
#include "ci_iis.h"
#include "ci_scu.h"
#include <stdbool.h>
#ifdef __cplusplus
 extern "C" {
#endif


typedef struct
{
    //!Master-slave mode of codec
    // iis_mode_sel_t mode;
    //!Data format
    // iis_data_format_t data_format;
    //!block size (how many bytes of data to send for one interrupt, the starting address of the data to be sent in the next frame needs to be filled in in the interrupt)
    int32_t block_size;
    //!Ratio of SCK and LRCK clock frequencies
    // IIS_SCK_LRCK_WID_t sck_lrck_rate;
}audio_pre_rslt_out_init_t;


void audio_pre_rslt_out_play_card_init(void);
void audio_pre_rslt_write_data(const int16_t* rslt, const int16_t* origin);
void audio_pre_rslt_stop(void);
void audio_pre_rslt_start(void);
/**
 * @}
 */


#ifdef __cplusplus
}
#endif

#endif
/***************** (C) COPYRIGHT Chipintelli Technology Co., Ltd. *****END OF FILE****/





