#ifndef _M_VOLUME_H_
#define _M_VOLUME_H_

#include <stdbool.h>
#include <stdint.h>

#define M_VOLUME_MIN_LEVEL  1U
#define M_VOLUME_MAX_LEVEL  7U

/* Restore level and mute from NV and apply them to the codec. */
void m_volume_init(void);

uint8_t m_volume_get(void);

/* Valid level 1..7 (also unmutes); invalid leaves it unchanged. Returns the level in force. */
uint8_t m_volume_set(uint8_t level);

bool m_volume_is_muted(void);
void m_volume_set_muted(bool muted);

#endif /* _M_VOLUME_H_ */
