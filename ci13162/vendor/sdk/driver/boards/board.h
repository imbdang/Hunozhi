#ifndef __CI_BOARD_H__
#define __CI_BOARD_H__

#include "app_config.h"
#include "ci_system.h"

#define STRINGIFY(x) #x
#define TOSTRING(x) STRINGIFY(x)
#define CONCAT(a,b) a##b
#define INCLUDE_BOARD_HEADER(a,b) TOSTRING(CONCAT(a,b).h)
#define PREFEX  ci
#include INCLUDE_BOARD_HEADER(PREFEX, CI_CHIP_TYPE)

#include BOARD_CONFIG_FILE

//**Baud rate adaptive function configuration
#if (USE_EXTERNAL_CRYSTAL_OSC == 0)     //When using the internal RC, it is recommended to turn on baud rate adaptation (requires electronic control to add corresponding support).
#undef UART_BAUDRATE_CALIBRATE
#define UART_BAUDRATE_CALIBRATE         0  // Project override: fixed-baud, send-only number export (no VMUP), so baud calibration is off. (Board default was 1 for internal-RC baud adaptation; re-enable if you switch back to the VMUP protocol with a host that does baud sync.)
#endif

/**
 * @brief Pin multiplexing configured as UART function
 *
 * @param UARTx UART group: UART0, UART1
 */
void pad_config_for_uart(UART_TypeDef *UARTx);

/**
 * @brief Pin multiplexing configured as IIS function
 */
void pad_config_for_iis(void);

/**
 * @brief Pin multiplexing is configured as GPIO, used to control the power amplifier enable
 *
 */
void pad_config_for_power_amplifier(void);

/**
 * @brief Turn on the power amplifier
 *
 */
void power_amplifier_on(void);

/**
 * @brief Turn off power amplifier enable
 *
 */
void power_amplifier_off(void);

/**
  * @Function: Pin multiplexing configured as IIC function
  * @
  */
void pad_config_for_i2c(void);

/**
 * @brief Recording codec registration
 *
 */
void audio_in_codec_registe();


/**
 * @brief Initialization of voice preprocessing using IIS output function
 * 
 */
void audio_pre_rslt_out_codec_init(void);

#endif //__CI_BOARD_H__

