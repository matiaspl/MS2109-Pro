/* C body for the CC00 normal callback; the entry bridge is in overlay_entry.c. */
#include <stdint.h>
#include <mcs51/8051.h>

#include "normal_dispatch.h"
#include "profile.h"

#define XDATA8(address) \
    (*((volatile __xdata uint8_t *)(uint16_t)(address)))

void overlay_callback_c(uint8_t command)
{
    XDATA8(0xDE0B) = command;
    apply_startup_profile(command);
    dispatch_normal_command(command);
    dispatch_post_command(XDATA8(0xDE0B));
}
