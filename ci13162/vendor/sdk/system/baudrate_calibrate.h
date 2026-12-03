
#ifndef __BAUDRATE_CALIBRATE_H__
#define __BAUDRATE_CALIBRATE_H__


#include "sdk_default_config.h"
#include "ci_system.h"



// Perform a baud rate calibration
void baudrate_calibrate(UART_TypeDef *UARTx);

#if BAUDRATE_SCAN_EN
typedef void(*send_sync_req_func_t)(void);

// Baud rate calibration module initialization function
void baudrate_calibrate_init(UART_TypeDef *UARTx, uint32_t baudrate, send_sync_req_func_t send_sync_req_func);

// Start a baud rate calibration
void baudrate_calibrate_start(void);

// If baud rate calibration is in progress, stop this baud rate calibration and automatically resume next time.
void baudrate_calibrate_stop(void);

// If baud rate calibration is in progress, wait until the calibration is completed before returning
void baudrate_calibrate_wait_finish(void);

// When the voice protocol module receives a synchronous ACK, it notifies that the ACK has been received by calling this interface.
void baudrate_calibrate_set_ack();

//Set the flag for the end of the baud rate calibration task
void set_baudrate_cali_close_flag();

//Get the flag indicating whether the baud rate calibration task has ended
uint8_t get_baudrate_cali_close_flag();
#endif

#endif /* UART_BAUDRATE_CALIBRATE */

