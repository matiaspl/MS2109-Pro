/*
 * C reconstruction of the saved EEPROM overlay's command tables at
 * CODE 0xD03A and 0xD0FE. Function bodies at other addresses are translated
 * separately and called through the interfaces below.
 */
#include <stdint.h>
#include <mcs51/8051.h>

#include "normal_dispatch.h"
#include "procamp_sync.h"
#include "rom_services.h"

#define XDATA8(address) \
    (*((volatile __xdata uint8_t *)(uint16_t)(address)))

volatile __data __at (0x36) uint8_t mode_selector;
volatile __data __at (0x37) uint8_t mode_state;
__sbit __at (0x00) signal_change_pending;

/* Recovered overlay subroutines, translated in separate source units. */
extern void initialize_video_mode(void);       /* CODE 0xD27F */
extern void update_signal_video_state(void);   /* CODE 0xD1BA */
extern void load_default_video_table(void);     /* CODE 0xD118; mask-ROM 6345 */

#include "cadence.h"
static void reset_mailbox_state(void)
{
    XDATA8(0xC781) = 0x04;
    XDATA8(0xC783) = 0x20;
    XDATA8(0xC782) = 0x1C;
    XDATA8(0xF80B) = 0xC1;
    XDATA8(0xF814) = 0x23;
    XDATA8(0xC697) = 0x02;
}

static void select_default_video_mode(void)
{
    XDATA8(0xFE20) = 0x2A;
    initialize_video_mode();
    XDATA8(0xF92C) = 0x20;
    XDATA8(0xE33C) = 0xF5;
    XDATA8(0xE33D) = 0x0F;
    XDATA8(0xE33E) = 0x00;
    XDATA8(0xE33F) = 0x00;
    XDATA8(0xF805) &= 0xFC;
}

static void refresh_audio_endpoint_state(void)
{
    if ((XDATA8(0xEFE0) & 0x40) == 0)
        return;

    XDATA8(0xEFE8) = 0x40;
    XDATA8(0xEFE9) = 0;
    XDATA8(0xEFEA) = 0;
    XDATA8(0xEFEB) = 0;
    XDATA8(0xC776) = 0;
    XDATA8(0xC777) = 0xC8;
}

static void clear_stream_state(void)
{
    XDATA8(0xC54F) = 0;
    XDATA8(0xEFD0) = 0;
    XDATA8(0xEFD1) = 0x30;
    XDATA8(0xEFD2) = 0;
    XDATA8(0xEFD3) = 0;
}

/* CODE 0xD03A's inline three-byte table, expressed as a C switch. */
void dispatch_normal_command(uint8_t command)
{
    switch (command) {
    case 0x00:
        reset_mailbox_state();
        break;
    case 0x01:
    case 0x0B:
        select_default_video_mode();
        break;
    case 0x02:
        sync_procamp_shadow_to_hardware();
        refresh_audio_endpoint_state();
        break;
    case 0x0A:
        XDATA8(0xF9AF) = 0x22;
        break;
    case 0x0C:
        if (signal_change_pending)
            update_signal_video_state();
        XDATA8(0xF9AF) = 0x22;
        XDATA8(0xF9AF) = 0x02;
        break;
    case 0x0E:
        tune_rate();
        initialize_video_mode();
        break;
    case 0x0F:
        clear_stream_state();
        break;
    case 0x14:
        update_signal_video_state();
        rom_run_command(0xFF);
        break;
    default:
        /* The saved jump table's default target is a RET. */
        break;
    }
}

/* CODE 0xD0FE runs after the command-table handler returns. */
void dispatch_post_command(uint8_t command)
{
    switch (command) {
    case 0x00:
        XDATA8(0xDE0C) = 0;
        return;
    case 0x08:
        load_default_video_table();
        return;
    default:
        return;
    }
}
