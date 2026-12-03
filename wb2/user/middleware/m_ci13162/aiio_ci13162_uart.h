/**
 * @file aiio_ci13162_uart.h
 * @brief CI13162 voice command UART interface.
 */

#ifndef AIIO_CI13162_UART_H
#define AIIO_CI13162_UART_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/** @brief Handle one speaker volume response received from the CI13162.
 *
 *  @param[in]  level   Current speaker volume level from 0 to 7, where 0 is mute.
 *  @param[in]  result  Request result: 1 when accepted, otherwise 0.
 *  @param[in]  muted   1 when the speaker is muted, otherwise 0.
 *  @return     None.
 *  @note       The cached level and muted state are updated before the call.
 */
typedef void (*aiio_ci13162_volume_info_cb_t)(uint8_t level,
                                              uint8_t result,
                                              uint8_t muted);

/** Audio transfer commands sent by the CI13162 (cmd 30 AUDIO_START is sent by WB2). */
#define AIIO_CI13162_AUDIO_REQ 31U /**< data=[n0,n1]: send the next n raw bytes */
#define AIIO_CI13162_AUDIO_END 32U /**< data=[]: all bytes received, playback finished */

/** @brief Handle one audio command received from the CI13162.
 *
 *  @param[in]  command  AIIO_CI13162_AUDIO_REQ or AIIO_CI13162_AUDIO_END.
 *  @param[in]  length   REQ: number of bytes wanted (uint16 little endian). END: 0.
 *  @return     None.
 *  @note       Called from the CI13162 UART RX task, right after the line is parsed.
 */
typedef void (*aiio_ci13162_audio_cb_t)(uint8_t command, uint16_t length);

/** @brief Drive the chip UART TX pin (UART1 TX GPIO4) idle-high before the port is remuxed.
 *
 *  @return      None.
 *  @note        The pin stays high so the CI13162 RX pin sees no garbage
 *               before the chip UART is initialized. Protocol bytes can
 *               still be sent later.
 */
void aiio_ci13162_uart_hold_tx_idle(void);

/** @brief Initialize power control pin (GPIO 17) and power the CI13162 voice IC ON.
 *
 *  @return      None.
 */
void aiio_ci13162_power_init(void);

/** @brief Initialize the CI13162 UART receiver and command processing task.
 *
 *  @return      Initialization result.
 *  @retval      0  Initialization succeeded.
 *  @retval      -1 Initialization failed.
 *  @note        UART1, TX GPIO4, RX GPIO3, 115200 baud. TX stays idle-high
 *               until a protocol write.
 */
int32_t aiio_ci13162_uart_init(void);

/** @brief Process queued CI13162 commands in application task context.
 *
 *  @return      None.
 */
void aiio_ci13162_uart_process(void);

/** @brief Process deferred CI13162 maintenance requests (version query).
 *
 *  @return     None.
 */
void aiio_ci13162_uart_poll(void);

/** @brief Send one speaker volume set request to the CI13162.
 *
 *  @param[in]  value  Absolute speaker volume level from 1 to 7.
 *  @return     Send status.
 *  @retval     0  Request `{"cmd":8,"data":[value]}` was sent.
 *  @retval     -1 Invalid value, UART unavailable, or send failure.
 */
int32_t aiio_ci13162_uart_send_volume(uint8_t value);

/** @brief Query the current speaker volume from the CI13162.
 *
 *  @return     Send status.
 *  @retval     0  Query `{"cmd":11,"data":[]}` was sent.
 *  @retval     -1 UART unavailable, or send failure.
 */
int32_t aiio_ci13162_uart_query_volume(void);

/** @brief Send one speaker mute request to the CI13162.
 *
 *  @return     Send status.
 *  @retval     0  Request `{"cmd":8,"data":[8]}` was sent.
 *  @retval     -1 UART unavailable, or send failure.
 */
int32_t aiio_ci13162_uart_send_mute(void);

/** @brief Register the application callback for speaker volume responses.
 *
 *  @param[in]  callback  Response callback, or NULL to disable delivery.
 *  @return     None.
 */
void aiio_ci13162_uart_set_volume_callback(
    aiio_ci13162_volume_info_cb_t callback);

/** @brief Register the application callback for audio REQ and END commands.
 *
 *  @param[in]  callback  Command callback, or NULL to disable delivery.
 *  @return     None.
 */
void aiio_ci13162_uart_set_audio_callback(aiio_ci13162_audio_cb_t callback);

/** @brief Send AUDIO_START with the MP3 size to the CI13162.
 *
 *  @param[in]  size  MP3 size in bytes.
 *  @return     Send status.
 *  @retval     0  Request `{"cmd":30,"data":[s0,s1,s2,s3]}` (uint32 little endian) was sent.
 *  @retval     -1 UART unavailable, or send failure.
 */
int32_t aiio_ci13162_uart_send_audio_start(uint32_t size);

/** @brief Send raw bytes (reply to AUDIO_REQ) to the CI13162.
 *
 *  @param[in]  data    Bytes to send.
 *  @param[in]  length  Number of bytes.
 *  @return     Send status.
 *  @retval     0  All bytes were sent.
 *  @retval     -1 UART unavailable, or send failure.
 *  @note       Waits for the TX mutex without timeout and sends nothing else
 *              while it holds it. The bytes are not traced on the log.
 */
int32_t aiio_ci13162_uart_send_raw(const uint8_t *data, uint32_t length);

/** @brief Read the cached speaker volume level.
 *
 *  @param[out]  level  Destination for the cached level from 0 to 7, where 0 is mute.
 *  @return      Cache status.
 *  @retval      0  A valid cached level was copied.
 *  @retval      -1 The pointer is NULL or no valid response has been received.
 *  @note        This function never sends a UART request. Boot starts with
 *               no cache (valid=0), which is not mute.
 */
int32_t aiio_ci13162_uart_get_volume(uint8_t *level);

/** @brief Read the cached speaker volume level and muted state.
 *
 *  @param[out]  level  Destination for the cached level from 0 to 7.
 *  @param[out]  muted  Destination for the muted flag, 1 when muted.
 *  @return      Cache status.
 *  @retval      0  A valid cached state was copied.
 *  @retval      -1 A pointer is NULL or no valid response has been received.
 *  @note        This function never sends a UART request.
 */
int32_t aiio_ci13162_uart_get_volume_state(uint8_t *level, uint8_t *muted);

/** @brief Ask the CI13162 for its firmware version.
 *
 *  @return      Send result.
 *  @retval      0  Query `{"cmd":3,"data":[]}` was sent.
 *  @retval      -1 UART is not ready.
 *  @note        The chip reply `{"cmd":3,"data":[<version>]}` is cached when received.
 */
int32_t aiio_ci13162_uart_request_version(void);

/** @brief Get the cached CI13162 firmware version.
 *
 *  @return      Cached firmware version, or 0 if no valid reply has been received.
 *  @note        This function only reads the cache and never sends a UART query.
 */
uint32_t aiio_ci13162_uart_get_voice_version(void);

#endif /* AIIO_CI13162_UART_H */
