#include "hardware.h"
#include "system_typedef.h"

/** Map a VOICEBOX button index to its GPIO pin, or -1 if out of range. */
static int hw_button_voicebox_pin(uint32_t index)
{
    static const uint8_t pins[BTN_VOICEBOX_COUNT] = BTN_VOICEBOX_PINS;

    if (index >= BTN_VOICEBOX_COUNT)
    {
        return -1;
    }
    return (int)pins[index];
}

void hw_button_config(uint32_t index)
{
    int pin = hw_button_voicebox_pin(index);
    if (pin >= 0)
    {
        gpio_set_input(pin);
    }
}

uint32_t hw_btn_read(uint32_t index)
{
    int pin = hw_button_voicebox_pin(index);
    if (pin >= 0)
    {
        return (uint32_t)gpio_get_level(pin);
    }
    return BTN_VOICEBOX_IDLE_LEVEL;
}
