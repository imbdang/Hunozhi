#ifndef _HARDWARE_H_
#define _HARDWARE_H_

#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <bl_gpio.h>
#include "app_config.h"
#include "system_typedef.h"

#define gpio_get_level bl_gpio_input_get_value
#define gpio_set_level bl_gpio_output_set

#define LED_STT_VOICEBOX 2

#define LED_STT_ON 0
#define LED_STT_OFF 1

/* VOICEBOX V2: index 0 = volume up, 1 = function (config), 2 = volume down */
#define BTN_VOICEBOX_VOLUME_UP_PIN 21
#define BTN_VOICEBOX_FUNCTION_PIN 20
#define BTN_VOICEBOX_VOLUME_DOWN_PIN 0
#define BTN_VOICEBOX_COUNT 3U
#define BTN_VOICEBOX_PINS                \
    {BTN_VOICEBOX_VOLUME_UP_PIN,         \
     BTN_VOICEBOX_FUNCTION_PIN,          \
     BTN_VOICEBOX_VOLUME_DOWN_PIN}
/* Pressed = 0, internal pull-up on every VOICEBOX button */
#define BTN_VOICEBOX_IDLE_LEVEL 1

extern uint32_t device_type;

/* timer */
uint32_t sys_get_tick_ms(void);

/* button */
void hw_button_config(uint32_t index);
uint32_t hw_btn_read(uint32_t index);

/* led */
void hw_led_stt_cfg(void);
void hw_led_stt_on(void);
void hw_led_stt_off(void);
void hw_toggle_led_stt(void);

/* hardware init. should call this api first */
void gpio_set_output(int pin);
void gpio_set_input(int pin);

#endif
