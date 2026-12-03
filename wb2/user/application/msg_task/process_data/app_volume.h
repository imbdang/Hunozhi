/**
 * @file app_volume.h
 * @brief Application-level speaker volume control over MQTT and UART.
 */

#ifndef APP_VOLUME_H
#define APP_VOLUME_H

#include <stdbool.h>
#include <stdint.h>

#include "cJSON.h"

/** @brief Initialize speaker volume request state and UART callbacks.
 *
 *  @return     None.
 */
void app_volume_init(void);

/** @brief Handle one MQTT request to set the absolute speaker volume.
 *
 *  @param[in]  js_root  Parsed MQTT request object.
 *  @return     None.
 *  @note       Accepted SET levels are 1..7. Mute (0) is not accepted via SET.
 */
void app_volume_set(cJSON *js_root);

/** @brief Handle one MQTT request to get the current speaker volume.
 *
 *  @param[in]  js_root  Parsed MQTT request object.
 *  @return     None.
 */
void app_volume_get(cJSON *js_root);

/** @brief Process speaker volume timeout and late-response drain state.
 *
 *  @return     None.
 *  @note       Call periodically from application task context.
 */
void app_volume_poll(void);

/** @brief Step the speaker volume one level up or down from a physical button.
 *
 *  @param[in]  up  true to raise the volume, false to lower it.
 *  @return     false when busy (nothing sent), otherwise true
 *              (request sent, or the TX failure was already reported).
 *  @note       Asks the chip first when the level is unknown. The result is reported
 *              to the App as MQTT 225 with u=0 and act_id=SRC_ACTION_DEVICE.
 */
bool app_volume_button_step(bool up);

#endif /* APP_VOLUME_H */
