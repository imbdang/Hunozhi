#ifndef _PROCESS_H_
#define _PROCESS_H_

#include <stdbool.h>
#include <stdint.h>

#include "main_task.h"

/* ---- data_frame.c: JSON frames on UART0, {"cmd":<u8>,"data":[<u8>,...]}\r\n ---- */

#define DATA_FRAME_MAX_DATA_LEN  24U

/* Reads one line into cmd and data[DATA_FRAME_MAX_DATA_LEN]; false if it is
 * not a valid frame. */
bool data_frame_parse(const char *line, uint8_t *cmd, uint8_t *data, uint8_t *len);

/* Builds one frame and sends it whole, or nothing if it does not fit. */
void data_frame_send(uint8_t cmd, const uint8_t *data, uint8_t len);
void data_frame_send_value(uint8_t cmd, uint32_t value);

/* ---- process.c: commands from the MCU ---- */

/* UART RX task: one received line. A valid frame goes to the main task. */
void process_on_line(const char *line, uint16_t len);

/* Main task, MAIN_SIG_MCU_COMMAND: runs the handler of msg->arg from the table. */
void process_mcu_command(const main_msg_t *msg);

#endif /* _PROCESS_H_ */
