#include "hardware.h"
#include <aos/kernel.h>

uint32_t device_type = VOICEBOX;
/* refer to system_typedef.h/device_type_t */
char *gs_dev_type[] = {"voiceboxv1"};

void gpio_set_output(int pin)
{
    bl_gpio_enable_output(pin, 1, 0);
}

void gpio_set_input(int pin)
{
    bl_gpio_enable_input(pin, 1, 0);
}

uint32_t sys_get_tick_ms(void) { return (uint32_t)aos_now_ms(); }
