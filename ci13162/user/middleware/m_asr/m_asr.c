/**
 * @file    m_asr.c
 * @brief   Offline ASR engine bring-up. Ported from the SDK sample's task_init
 *          (the ASR/codec/SSP/player section). Ordering matters:
 *            1. ciss_init (engine core) must precede codec-manager init,
 *            2. then audio-capture hardware (hw_audio_init -> codec manager + mic),
 *            3. then the flash partition table and cmd_info,
 *            4. then register the SSP front-end pipeline,
 *            5. then the DNN runtime and the ASR processing pipeline,
 *            6. then the prompt player.
 */
#include <stdbool.h>
#include <stdint.h>

#include "FreeRTOS.h"
#include "task.h"

#include "app_config.h"             /* APP_FIXED_ADC_GAIN_DB */
#include "sdk_default_config.h"     /* DECODER_MIN_ACTIVE, AUDIO_PLAYER_ENABLE, DECODER_BEAM */
#include "status_share.h"           /* ciss_init, ciss_set, CI_SS_* */
#include "alg_preprocess.h"         /* set_ssp_registe, ci_ssp_st */
#include "simple_mp3_player.h"      /* smp_init */
#include "ci_audio_wrapfft.h"       /* stft_istft_config_t */
#include "ci_assert.h"              /* CI_ASSERT */
#include "asr_process_callback.h"   /* asr_flash_init, asr_process_init */
#include "hardware.h"               /* hw_audio_init */
#include "m_asr.h"

/* SSP front end. This SDK only has the STFT/ISTFT pair, used when the codec
 * input is resampled from 32 kHz; otherwise the mic frames go straight to ASR.
 * set_ssp_registe() keeps these pointers. */
#if INNER_CODEC_AUDIO_IN_USE_RESAMPLE
static const stft_istft_config_t s_stft_config =
{
    .sample_frequency = 32000,                      /* sample rate */
    .frame_size = 1024,                             /* window length */
    .frame_shift = AUDIO_CAP_POINT_NUM_PER_FRM * 2, /* frame shift */
    .fft_frm_size = 1024,                           /* valid FFT input points */
    .fft_size = 513,                                /* positive frequency bins, N/2 + 1 */
    .result_out_channel = 1,
    .psd_compute_channel_num = 0,
    .time_pre_emphasis_enable = false,
    .downsampled_enable = true,
    .fe_psd_enable = false
};
#endif

/* module_config NULL disables that module. */
static ci_ssp_config_t s_ci_ssp =
{
#if INNER_CODEC_AUDIO_IN_USE_RESAMPLE
    .stft  = {.module_config = (void *)&s_stft_config},
    .istft = {.module_config = (void *)&s_stft_config},
#else
    .stft  = {.module_config = NULL},
    .istft = {.module_config = NULL},
#endif
};

static audio_capture_t s_audio_capture =
{
#if INNER_CODEC_AUDIO_IN_USE_RESAMPLE
    .frame_length = AUDIO_CAP_POINT_NUM_PER_FRM * 2, /* 32 kHz: 320 input points */
#else
    .frame_length = AUDIO_CAP_POINT_NUM_PER_FRM,     /* 16 kHz: 160 input points */
#endif
    .mic_channel_num = 1,
    .ref_channel_num = 0,
};

/* libasr (SDK 3.0): registers the NN runtime and the working memory it shares
 * with the mp3 player. No public header; prototype from the SDK sample. */
extern bool dnn_module_reg_by_user_cfg(uint32_t share_mem_size);

void m_asr_init(void)
{
    /* 1. ASR engine core. ciss_init for bnpu must be called after mailboxboot_sync,
     *    and before the codec manager is initialized. */
    ciss_init();
    ciss_set(CI_SS_DECODER_MIN_ACTIVE, DECODER_MIN_ACTIVE);
    float beam = DECODER_BEAM;
    ciss_set(CI_SS_DECODER_BEAM, *(uint32_t *)&beam);

    /* 2. Audio-capture hardware: codec manager + mic codec + fixed ADC gain. */
    hw_audio_init();

    /* 3. Flash control, partition table and cmd_info. SDK 3.0 took this out
     *    of asr_process_init(). */
    asr_flash_init();

    /* 4. Register the voice front-end (SSP) signal-processing pipeline. */
    set_ssp_registe(&s_audio_capture, (ci_ssp_st *)&s_ci_ssp, sizeof(s_ci_ssp) / sizeof(ci_ssp_st));

    /* 5. DNN runtime, then the ASR processing pipeline: asr_process_init()
     *    needs the module registered. It also sets the VAD pre-roll from
     *    VAD_START_BACK_FRAMES (app_config.h: APP_VAD_ROLL_FRAMES). */
    if (!dnn_module_reg_by_user_cfg(AUDIO_SHARE_MEM_SIZE))
    {
        CI_ASSERT(0, "dnn module\n");
    }
    asr_process_init();

    /* VAD start/silence threshold factor (libasr freq_vad.c:575, prototype from
     * the linked ELF's DWARF). */
    extern void set_freqvad_start_para_gain(short vad_start_gain_t);
    set_freqvad_start_para_gain((short)APP_VAD_START_GAIN);

    /* 6. Prompt player. */
    #if AUDIO_PLAYER_ENABLE
    smp_init();
    #endif
}
