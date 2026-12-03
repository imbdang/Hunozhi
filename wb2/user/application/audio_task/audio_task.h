/**
 * @file audio_task.h
 * @brief Download an MP3 over HTTP and feed it to the CI13162 (UART cmd 30/31/32).
 */
#ifndef _AUDIO_TASK_H_
#define _AUDIO_TASK_H_

/** What started a playback. */
typedef enum
{
    AUDIO_TRIGGER_GOT_IP = 0, /* first station IP of this boot */
    AUDIO_TRIGGER_BUTTON,     /* short press of the function button */
} audio_trigger_t;

/* need call from main at start-up, before Wi-Fi and the buttons */
void audio_task_init(void);

/* task entry, started by task_list_create(TASK_ID_AUDIO) */
void audio_task(void *param);

/** @brief Ask the audio task to download and play the file.
 *
 *  @param[in]  source  What started it. AUDIO_TRIGGER_GOT_IP is taken only once per boot.
 *  @note       Does not block. Ignored by the audio task while a playback is active.
 */
void audio_task_trigger(audio_trigger_t source);

#endif /* _AUDIO_TASK_H_ */
