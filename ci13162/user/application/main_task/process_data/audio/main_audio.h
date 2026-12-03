#ifndef _MAIN_AUDIO_H_
#define _MAIN_AUDIO_H_

#include <stdbool.h>
#include <stdint.h>

#include "main_task.h"

/*
 * MP3 pulled from the MCU over UART0 and played like a prompt.
 *   MCU  CMD_AUDIO_START [size u32 LE]
 *   chip CMD_AUDIO_REQ [n u16 LE]   MCU replies n raw bytes   (repeated)
 *   chip CMD_AUDIO_END []           all bytes received, playback finished
 * The UART ISR stores the raw bytes in a 1 KB ring; the mp3 player task reads
 * the ring; the main task sends every REQ and the END.
 */

typedef enum
{
    MAIN_AUDIO_EV_DATA = 0,     /* a chunk arrived, or the player took data */
    MAIN_AUDIO_EV_PLAY_END,     /* the player finished or was stopped */
} main_audio_event_t;

/* CMD_AUDIO_START: start pulling and playing. Main task. */
void main_audio_start_cmd(const main_msg_t *msg);

/* MAIN_SIG_AUDIO, arg = main_audio_event_t. Main task. */
void main_audio_event(const main_msg_t *msg);

/* UART0 RX ISR, every byte: true if it was taken as raw reply to a REQ. */
bool main_audio_rx_isr(uint8_t byte);

#endif /* _MAIN_AUDIO_H_ */
