/* Source translation of the saved EEPROM overlay routine at CODE 0xD238. */
#include <stdint.h>
#include <mcs51/8051.h>
#include "procamp_sync.h"

/* CODE 0xD238 uses the stock state/shadow locations below. */
volatile __xdata __at (0xF1F0) uint8_t video_status;
volatile __xdata __at (0xC6A0) uint8_t brightness_shadow;
volatile __xdata __at (0xC6A2) uint8_t contrast_shadow;
volatile __xdata __at (0xC6A4) uint8_t hue_shadow;
volatile __xdata __at (0xC6A6) uint8_t saturation_shadow;
volatile __xdata __at (0xFE90) uint8_t brightness_register;
volatile __xdata __at (0xFE91) uint8_t contrast_register;
volatile __xdata __at (0xFE93) uint8_t hue_register;
volatile __xdata __at (0xFE92) uint8_t saturation_register;
volatile __data __at (0x3B) uint8_t procamp_update_pending;

/* IE.7; CODE 0xD238 explicitly clears and then sets this bit. */
__sbit __at (0xAF) EA;

void sync_procamp_shadow_to_hardware(void)
{
    if (video_status != 0 || procamp_update_pending == 0)
        return;

    EA = 0;
    brightness_register = brightness_shadow;
    contrast_register = contrast_shadow;
    hue_register = hue_shadow;
    saturation_register = saturation_shadow;
    procamp_update_pending = 0;
    EA = 1;
}
