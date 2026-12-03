/**
 * @file    hardware.c
 * @brief   Board / chip / audio-capture hardware bring-up.
 *
 *          Ported from the SDK sample's main.c (hardware_default_init / platform_init)
 *          and the codec/ADC-gain setup that lived in its task_init.
 */
#include <stdio.h>
#include <string.h>
#include "FreeRTOS.h"
#include "task.h"
#include "sdk_default_config.h"
#include "ci_core_eclic.h"
#include "ci_core_misc.h"
#include "ci_spiflash.h"
#include "ci_gpio.h"
#include "ci_flash_data_info.h"
#include "board.h"
#include "ci_uart.h"
#include "ci_dpmu.h"
#include "romlib_api.h"
#include "ci_log.h"
#include "ci_iwdg.h"
#include "ci_debug_config.h"
#include "codec_manager.h"
#include "ci13lc_codec.h"
#include "asr_process_callback.h"
#include "alg_preprocess.h"
#include "port_api.h"
#include "hardware.h"

#define STRINGIFY(x)    #x
#define TOSTRING(x)     STRINGIFY(x)

/**
 * @brief Verify the configured CI_CHIP_TYPE is one the board actually supports.
 */
static void hw_check_chip_name(void)
{
    char *a = TOSTRING(BD_SURPPORT_CHIP_NAME);
    char *b = TOSTRING(CI_CHIP_TYPE);
    if (!strstr(a, b))
    {
        ci_logerr(LOG_SYS_INFO, "CI_CHIP_TYPE error\n");
    }
}

void hw_init(void)
{
    /* Peripheral reset / hardware default register init. */
    #if ((!USE_V5) && (!USE_V7))
    extern void SystemInit(void);
    SystemInit();
    #endif

    /* Interrupt priority grouping + enable global interrupts. */
    eclic_priority_group_set(ECLIC_PRIGROUP_LEVEL3_PRIO0);
    eclic_global_interrupt_enable();
    enable_mcycle_minstret();

    /* Maskrom lib + platform init. */
    maskrom_lib_init();
    init_platform();

    /* Internal vs external 1.1V. */
    #if !(USE_INNER_LDO3)
    dpmu_ldo3_en(false);
    dpmu_set_pmu_update_en(DPMU_UPDATE_EN_LDO3);
    #endif

    /* Bring flash up in XIP mode. */
    extern void flash_init_to_xip(void);
    flash_init_to_xip();

    void debug_mode_init_code_in_flash();
    debug_mode_init_code_in_flash();

    /* Enable ICACHE. */
    write_csr(0x7CA, 0x01);
    scu_unlock_system_config();
    *(volatile uint32_t *)(HAL_SCU_BASE + 0X2D4) = 1;
    scu_lock_system_config();
}

_XIF_ void hw_platform_init(void)
{
    #if CONFIG_CI_LOG_UART
    ci_log_init();      /* init log module (only when a log UART is configured) */
    #if COMMAND_LINE_CONSOLE_EN
    vUARTCommandConsoleStart(256, 4);
    #endif
    #endif

    /* UART0 is reserved for JSON commands and firmware update; SDK log stays off. */

    #if CONFIG_SYSTEMVIEW_EN
    SEGGER_SYSVIEW_Conf();
    vSYSVIEWUARTInit();
    ci_logdebug(CI_LOG_DEBUG, "Segger Sysview Control Block Detection Address is 0x%x\n", &_SEGGER_RTT);
    #endif

    hw_check_chip_name();

    /* IWDG is opened by hardware by default; configure it to reset the system. */
    iwdg_config_reset(HAL_IWDG_BASE);
}

void hw_audio_init(void)
{
    /* Codec manager + register the mic-capture codec. */
    cm_init();
    audio_in_codec_registe();

    /* Fixed gain: disable the codec's dynamic ALC and pin a constant ADC gain.
     * In steady fan noise the dynamic ALC keeps stepping gain, clipping loud onsets
     * and dropping quiet trailing syllables; a fixed gain keeps the level stable.
     * Tune APP_FIXED_ADC_GAIN_DB in app_config.h (range -18..28, rec. 15..28). */
    cm_set_codec_alc(HOST_MIC_RECORD_CODEC_ID, CM_CHA_LEFT, DISABLE);
    cm_set_codec_adc_gain(HOST_MIC_RECORD_CODEC_ID, CM_CHA_LEFT, APP_FIXED_ADC_GAIN_DB);

    /* High-pass cut-off. icodec_init(), run by audio_in_codec_registe() above,
     * programs 20 Hz with the only full write of this register; the ALC and
     * LPF helpers change other bits, so the value set here holds. */
    (void)hw_audio_set_hpf_hz(APP_MIC_HPF_HZ);
}

bool hw_audio_set_hpf_hz(uint16_t hz)
{
    inner_codec_highpass_cut_off_t cut_off;

    switch (hz)
    {
    case 1U:
        cut_off = INNER_CODEC_HIGHPASS_CUT_OFF_1HZ;
        break;
    case 20U:
        cut_off = INNER_CODEC_HIGHPASS_CUT_OFF_20HZ;
        break;
    case 245U:
        cut_off = INNER_CODEC_HIGHPASS_CUT_OFF_245HZ;
        break;
    case 612U:
        cut_off = INNER_CODEC_HIGHPASS_CUT_OFF_612HZ;
        break;
    default:
        return false;
    }
    inner_codec_hp_filter_config(INNER_CODEC_GATE_ENABLE, cut_off);
    return true;
}
