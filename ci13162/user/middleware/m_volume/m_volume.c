#include <stdbool.h>
#include <stdint.h>

#include "ci_nvdata_manage.h"
#include "codec_manager.h"
#include "glue.h"
#include "m_volume.h"
#include "prompt_player.h"
#include "simple_mp3_player.h"

#define M_VOLUME_NVDATA_ID  (NVDATA_ID_USER_START + 1U)   /* mute flag, 0/1 */

static bool s_muted = false;

static bool level_is_valid(uint8_t level)
{
    return (level >= M_VOLUME_MIN_LEVEL) && (level <= M_VOLUME_MAX_LEVEL);
}

static void apply_output(void)
{
    if (!s_muted)
    {
        audio_play_set_vol_gain(VOLUME_DAC_GAIN(m_volume_get()));
    }
    (void)cm_set_codec_mute(PLAY_CODEC_ID, CODEC_OUTPUT, CM_CHA_TWO_CHA, s_muted ? ENABLE : DISABLE);
}

void m_volume_init(void)
{
    uint8_t level = VOLUME_DEFAULT;
    uint8_t muted = 0U;
    uint16_t len = 0U;

    if ((cinv_item_read(NVDATA_ID_VOLUME, sizeof(level), &level, &len) != CINV_OPER_SUCCESS) ||
        (len != sizeof(level)) || !level_is_valid(level))
    {
        level = VOLUME_DEFAULT;
        (void)cinv_item_init(NVDATA_ID_VOLUME, sizeof(level), &level);
    }
    (void)vol_set((char)level);

    len = 0U;
    if ((cinv_item_read(M_VOLUME_NVDATA_ID, sizeof(muted), &muted, &len) != CINV_OPER_SUCCESS) ||
        (len != sizeof(muted)) || (muted > 1U))
    {
        muted = 0U;
        (void)cinv_item_init(M_VOLUME_NVDATA_ID, sizeof(muted), &muted);
    }
    s_muted = (muted != 0U);
    apply_output();
}

uint8_t m_volume_get(void)
{
    uint8_t level = vol_get();

    return level_is_valid(level) ? level : M_VOLUME_MIN_LEVEL;
}

bool m_volume_is_muted(void)
{
    return s_muted;
}

void m_volume_set_muted(bool muted)
{
    uint8_t stored = muted ? 1U : 0U;

    if (s_muted != muted)
    {
        s_muted = muted;
        (void)cinv_item_write(M_VOLUME_NVDATA_ID, sizeof(stored), &stored);
    }
    apply_output();
}

uint8_t m_volume_set(uint8_t level)
{
    if (!level_is_valid(level))
    {
        return m_volume_get();
    }
    /* Any valid volume change means the user wants speaker output back on. */
    if (s_muted)
    {
        m_volume_set_muted(false);
    }
    level = vol_set((char)level);
    apply_output();
    return level;
}
