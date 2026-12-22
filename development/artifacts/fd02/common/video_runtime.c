/*
 * Hand translation of the video setup paths at CODE D118, D1BA and D27F.
 * Calls into the mask ROM remain explicit external services.
 */
#include <stdint.h>
#include <mcs51/8051.h>

#include "rom_services.h"
#include "video_runtime.h"
#include "factory_edid.h"

#define XDATA8(address) \
    (*((volatile __xdata uint8_t *)(uint16_t)(address)))

extern volatile __data __at (0x36) uint8_t mode_selector;
extern volatile __data __at (0x37) uint8_t mode_state;

static void update_video_timing(uint8_t reset_timing)
{
    uint8_t requested_high = XDATA8(0xC6C4);
    uint8_t requested_low = XDATA8(0xC6C5);
    uint8_t current_high = XDATA8(0xC6AF);
    uint8_t current_low = XDATA8(0xC6B0);
    uint8_t selected_high;
    uint8_t selected_low;
    uint8_t threshold_high;
    uint8_t threshold_low;
    uint8_t add_carry;

    if (current_high < requested_high ||
        (current_high == requested_high && current_low < requested_low)) {
        /* CE6B copies current R4:R5 into selected R6:R7 on borrow. */
        selected_high = current_high;
        selected_low = current_low;
    } else {
        selected_high = requested_high;
        selected_low = requested_low;
    }

    if (reset_timing &&
        (selected_high > 0x05 ||
         (selected_high == 0x05 && selected_low > 0xA0))) {
        selected_high = 0x05;
        selected_low = 0xA0;
    }

    /* CE6B stores R3 (low) at F8E6 and R2 (high) at F8E7. */
    XDATA8(0xF8E6) = selected_low;
    XDATA8(0xF8E7) = selected_high;

    /* Both CE6B comparisons use SETB C before low-then-high SUBB, so the
     * no-borrow path means strictly greater, not greater than or equal. */
    if (current_high > selected_high ||
        (current_high == selected_high && current_low > selected_low)) {
        threshold_low = (uint8_t)(selected_low + 0xE0);
        add_carry = (uint8_t)(selected_low >= 0x20);
        threshold_high = (uint8_t)((selected_high << 1) | add_carry);
        XDATA8(0xF8E1) =
            (current_high > threshold_high ||
             (current_high == threshold_high && current_low > threshold_low))
                ? 0x53 : 0x4B;
    } else {
        XDATA8(0xF8E1) = 0x47;
    }

    if (XDATA8(0xC6AA) & 1) {
        XDATA8(0xF926) = 0x0F;
        XDATA8(0xF929) = 0x1F;
        XDATA8(0xF936) = 0x0F;
    } else {
        XDATA8(0xF926) = 0x05;
        XDATA8(0xF929) = 0x0B;
        XDATA8(0xF936) = 0x05;
    }

    XDATA8(0xF925) = 0xEF;
    XDATA8(0xF928) = 0xDE;
    XDATA8(0xF935) = 0xEF;
    XDATA8(0xF947) = 0x0C;
    XDATA8(0xF94A) = 0x12;

    /* Rotate high bit 0 into bit 7 while shifting the selected low byte. */
    XDATA8(0xF937) = (uint8_t)((selected_low >> 1) |
                               ((selected_high & 1u) << 7));
    XDATA8(0xF938) = (uint8_t)(selected_high >> 1);
    XDATA8(0xF939) = (uint8_t)((selected_low >> 1) |
                               ((selected_high & 1u) << 7));
    XDATA8(0xF93A) = (uint8_t)(selected_high >> 1);
    XDATA8(0xFD40) = selected_low;
    XDATA8(0xFD41) = selected_high;

    /* D26A receives selected R2:R3 through R6:R7, the request in R4:R5,
     * and zero in R3. */
    /* SDCC placed multi-argument call scratch at IRAM 08..0B, which
     * clobbers the ROM EP0 transfer count and setup packet. Stage directly. */
    rom_math_args[0] = selected_high;
    rom_math_args[1] = selected_low;
    rom_math_args[2] = XDATA8(0xC6C4);
    rom_math_args[3] = XDATA8(0xC6C5);
    rom_math_args[4] = 0;
    rom_math_five_to_timing();
    XDATA8(0xF8E0) = 0x01;
    XDATA8(0xFD00) = 0x01;
}

void initialize_video_mode(void)
{
    rom_video_mode_reset();
    XDATA8(0xF814) = 0x33;
    XDATA8(0xF814) = 0x32;
    rom_video_apply_timing();
}

void load_default_video_table(void)
{
    /* ROM 6345 reads the board EDID from CODE memory through the
     * FF:high:low pointer at DE05..DE07. */
    (void)ms2109_board_edid;
    __asm
        mov dptr, #0xde05
        mov a, #0xff
        movx @dptr, a
        inc dptr
        mov a, #(_ms2109_board_edid >> 8)
        movx @dptr, a
        inc dptr
        mov a, #_ms2109_board_edid
        movx @dptr, a
        lcall _rom_video_load_default_table
    __endasm;
}

void update_signal_video_state(void)
{
    uint16_t requested;
    uint16_t actual;
    uint8_t reset_timing;

    XDATA8(0xF806) = 0x30;
    requested = ((uint16_t)XDATA8(0xC6C6) << 8) | XDATA8(0xC6C7);
    actual = ((uint16_t)XDATA8(0xC6B1) << 8) | XDATA8(0xC6B2);

    if (actual >= requested && (XDATA8(0xC6AA) & 1)) {
        reset_timing = 0;
        if (mode_selector < 3 && mode_state > 0x0A &&
            XDATA8(0xC6B5) > 0x0B)
            XDATA8(0xF806) = 0x20;
    } else {
        reset_timing = 1;
    }
    update_video_timing(reset_timing);
}
