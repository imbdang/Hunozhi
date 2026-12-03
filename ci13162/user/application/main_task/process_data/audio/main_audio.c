#include "main_audio.h"
#include "process.h"

#include "commands.h"
#include "prompt_player.h"
#include "simple_mp3_player.h"
#include "task.h"
#include "debugger.h"

#define AUDIO_RING_LEN  1024U   /* power of two, >= one player read (1 KB) */
#define AUDIO_REQ_MAX   1024U

static volatile uint8_t s_ring[AUDIO_RING_LEN];
static volatile uint32_t s_in = 0U;         /* bytes received; the ISR counts them */
static volatile uint32_t s_out = 0U;        /* bytes the player took */
static volatile uint16_t s_raw_left = 0U;   /* raw bytes still due for the REQ in flight */
static volatile bool s_play_ended = false;
static volatile int32_t s_play_state = 0;   /* play end callback argument: 0 end, <0 stopped */
static uint32_t s_size = 0U;
static bool s_active = false;

/* ---------------- UART0 RX ISR ---------------- */

bool main_audio_rx_isr(uint8_t byte)
{
    BaseType_t woken = pdFALSE;

    if (s_raw_left == 0U)
    {
        return false;
    }
    s_ring[s_in & (AUDIO_RING_LEN - 1U)] = byte;
    s_in++;
    s_raw_left--;
    if (s_raw_left == 0U)
    {
        (void)main_task_post_isr(MAIN_SIG_AUDIO, MAIN_AUDIO_EV_DATA, &woken);
        portYIELD_FROM_ISR(woken);
    }
    return true;
}

/* ---------------- mp3 player task ---------------- */

/* SMP_READ_CALLBACK: waits until the ring holds size bytes (size <= 1 KB). */
static void audio_read(uint8_t *dst, uint32_t size)
{
    uint32_t i;

    while ((s_in - s_out) < size)
    {
        vTaskDelay(1);
    }
    for (i = 0; i < size; i++)
    {
        dst[i] = s_ring[(s_out + i) & (AUDIO_RING_LEN - 1U)];
    }
    s_out += size;
    (void)main_task_post(MAIN_SIG_AUDIO, MAIN_AUDIO_EV_DATA);
}

/* SMP_PLAY_END_CALLBACK: undo audio_play_start(), as a prompt does at its end. */
static void audio_play_end(int32_t state)
{
    audio_play_hw_pa_da_ctl(DISABLE, PLAYER_CONTROL_PA != 0);
    resume_asr();
    s_play_state = state;
    s_play_ended = true;
    (void)main_task_post(MAIN_SIG_AUDIO, MAIN_AUDIO_EV_PLAY_END);
}

/* ---------------- main task ---------------- */

/* Asks for as much as fits in the ring, at most AUDIO_REQ_MAX. */
static void audio_request(void)
{
    uint32_t n = s_size - s_in;
    uint32_t room = AUDIO_RING_LEN - (s_in - s_out);
    uint8_t data[2];

    if (n > room)
    {
        n = room;
    }
    if (n > AUDIO_REQ_MAX)
    {
        n = AUDIO_REQ_MAX;
    }
    if (n == 0U)
    {
        return;
    }
    data[0] = (uint8_t)n;
    data[1] = (uint8_t)(n >> 8);
    s_raw_left = (uint16_t)n;   /* armed before the REQ line leaves */
    DBG_INFO("AUDIO", "REQ %lu, rx %lu/%lu", (unsigned long)n, (unsigned long)s_in, (unsigned long)s_size);
    data_frame_send(CMD_AUDIO_REQ, data, sizeof(data));
}

/* Next REQ when none is in flight; END once every byte came and play ended. */
static void audio_pump(void)
{
    if (!s_active || (s_raw_left != 0U))
    {
        return;
    }
    if (s_play_ended)
    {
        s_out = s_in;           /* the player reads no more */
    }
    if (s_in < s_size)
    {
        audio_request();
    }
    else if (s_play_ended)
    {
        s_active = false;
        DBG_INFO("AUDIO", "END");
        data_frame_send(CMD_AUDIO_END, NULL, 0U);
    }
}

/* Same steps as a prompt (prompt_play_inner): ASR paused, PA on, player. */
static void audio_play_start(void)
{
    pause_asr();
    audio_play_hw_pa_da_ctl(ENABLE, PLAYER_CONTROL_PA != 0);
    vTaskDelay(pdMS_TO_TICKS(100));
    DBG_INFO("AUDIO", "play");
    smp_play_stream(s_size, audio_read, audio_play_end);
}

void main_audio_start_cmd(const main_msg_t *msg)
{
    if (msg->len != 4U)
    {
        DBG_DROP("CMD", "%u bad data", (unsigned int)msg->arg);
        return;
    }
    s_size = (uint32_t)msg->data[0] | ((uint32_t)msg->data[1] << 8) |
             ((uint32_t)msg->data[2] << 16) | ((uint32_t)msg->data[3] << 24);
    s_in = 0U;
    s_out = 0U;
    s_play_ended = false;
    s_active = true;
    DBG_INFO("AUDIO", "START %lu B", (unsigned long)s_size);
    audio_pump();               /* the first chunk comes in during the PA delay */
    audio_play_start();
}

void main_audio_event(const main_msg_t *msg)
{
    if (msg->arg == MAIN_AUDIO_EV_PLAY_END)
    {
        DBG_INFO("AUDIO", "play end %ld, rx %lu/%lu", (long)s_play_state,
                 (unsigned long)s_in, (unsigned long)s_size);
    }
    audio_pump();
}
