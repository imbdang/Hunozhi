/**
 * @file    hardware.h
 * @brief   Board / chip / audio-capture hardware bring-up for the offline voice
 *          control project. Wraps the chip init that the SDK sample kept inline
 *          in main.c into a small hardware layer (hw_* prefix).
 */
#ifndef _HARDWARE_H_
#define _HARDWARE_H_

#include <stdbool.h>
#include <stdint.h>
#include "app_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Pre-OS chip bring-up: system clock, interrupt controller, maskrom lib,
 *        flash XIP, ICACHE. MUST be the first call in main() (runs before flash XIP
 *        is ready, so it cannot live in flash-resident code).
 */
void hw_init(void);

/**
 * @brief Platform bring-up after hw_init(): debug log (only if CONFIG_CI_LOG_UART != 0),
 *        chip-name sanity check, independent watchdog reset config.
 */
void hw_platform_init(void);

/**
 * @brief Audio-capture hardware: codec manager init, mic codec registration and a
 *        fixed ADC gain (APP_FIXED_ADC_GAIN_DB). Must run in OS/task context because
 *        the codec driver uses RTOS APIs. Called from m_asr_init().
 */
void hw_audio_init(void);

/**
 * @brief Set the codec high-pass cut-off. Task context: the driver waits 1 ms.
 * @param hz 1, 20, 245 or 612 (the codec has no other cut-off).
 * @return false, with the filter unchanged, for any other value.
 */
bool hw_audio_set_hpf_hz(uint16_t hz);

#ifdef __cplusplus
}
#endif

#endif /* _HARDWARE_H_ */
