/**
 * @file    m_asr.h
 * @brief   Offline ASR engine bring-up: decoder/SSP front-end/recognition pipeline
 *          and the prompt player. Must run in OS/task context.
 */
#ifndef _M_ASR_H_
#define _M_ASR_H_

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief Initialize the ASR engine in the correct order:
 *        ciss core -> audio-capture hardware -> SSP register -> asr pipeline -> player.
 *        Call from the OS init task (after hw_init/hw_platform_init).
 */
void m_asr_init(void);

/*
 * Debug log (trace.c, DEBUGGER_ENABLE): one "[VAD] start" and one "[VAD] end"
 * line per voice span, with the VAD energies, the length and peak level of
 * the voice. Empty function when the debugger is compiled out; no work while
 * the log is turned off.
 */
void m_asr_trace_pcm(const int16_t *pcm, uint32_t samples);    /* audio task, every PCM frame */

#endif /* _M_ASR_H_ */
