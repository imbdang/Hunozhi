#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "app_config.h"
#include "status_share.h"
#include "debugger.h"
#include "m_asr.h"

#if DEBUGGER_ENABLE

/* 16 kHz audio */
#define TRACE_SAMPLES_PER_MS    16U
/* Text of one float (trace_float_text). */
#define TRACE_FLOAT_TEXT        16U

/* libasr, from docs/reverse. LTO-private names: if a library update renames
 * one, the link fails instead of reading the wrong place. */
extern float sg_cur_eng __asm__("sg_cur_eng.lto_priv.0");
extern float sg_back_eng __asm__("sg_back_eng.lto_priv.0");

/* Audio task: the current voice span. */
static volatile uint16_t s_peak = 0U;
static volatile uint32_t s_voice_samples = 0U;
static bool s_in_voice = false;

static unsigned int trace_voice_ms(void)
{
    return (unsigned int)(s_voice_samples / TRACE_SAMPLES_PER_MS);
}

/* Three decimals, no %f (the ROM printf may not have it). */
static void trace_float_text(float value, char *out)
{
    const char *sign = "";
    int32_t whole;
    int32_t milli;

    if (value < 0.0f)
    {
        sign = "-";
        value = -value;
    }
    if (value > 2.0e9f)
    {
        (void)sprintf(out, "%sbig", sign);
        return;
    }
    whole = (int32_t)value;
    milli = (int32_t)(((value - (float)whole) * 1000.0f) + 0.5f);
    if (milli >= 1000)
    {
        whole++;
        milli -= 1000;
    }
    (void)sprintf(out, "%s%ld.%03ld", sign, (long)whole, (long)milli);
}

void m_asr_trace_pcm(const int16_t *pcm, uint32_t samples)
{
    char e[TRACE_FLOAT_TEXT];
    char b[TRACE_FLOAT_TEXT];
    uint32_t vad;
    uint16_t peak = 0U;
    uint32_t i;

    if ((pcm == NULL) || !debugger_is_on())
    {
        return;
    }
    vad = (uint32_t)ciss_get(CI_SS_VAD_STATE);
    if ((vad != CI_SS_VAD_START) && (vad != CI_SS_VAD_ON))
    {
        if (s_in_voice)
        {
            s_in_voice = false;
            trace_float_text(sg_back_eng, b);
            DBG_INFO("VAD", "end v=%ums pk=%u b=%s", trace_voice_ms(), (unsigned int)s_peak, b);
        }
        return;
    }
    if (!s_in_voice)
    {
        /* New voice span. Energy and background of the VAD (apply_tdvad):
         * it starts above 2 x b x gain. */
        s_in_voice = true;
        s_peak = 0U;
        s_voice_samples = 0U;
        trace_float_text(sg_cur_eng, e);
        trace_float_text(sg_back_eng, b);
        DBG_INFO("VAD", "start e=%s b=%s", e, b);
    }
    for (i = 0; i < samples; i++)
    {
        int32_t sample = pcm[i];
        uint16_t level = (uint16_t)((sample < 0) ? -sample : sample);

        if (level > peak)
        {
            peak = level;
        }
    }
    if (peak > s_peak)
    {
        s_peak = peak;
    }
    s_voice_samples += samples;
}

#else

void m_asr_trace_pcm(const int16_t *pcm, uint32_t samples)
{
    (void)pcm;
    (void)samples;
}

#endif /* DEBUGGER_ENABLE */
