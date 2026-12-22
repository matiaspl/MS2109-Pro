/* Source-level equivalents of the calibrated common callback actions. */
#include <stdint.h>
#include <mcs51/8051.h>

#include "profile.h"

#define XDATA8(address) \
    (*((volatile __xdata uint8_t *)(uint16_t)(address)))

static const __code uint8_t current_controls[8] = {
    0xEE, 0xFF, 149, 0, 0, 0, 147, 0
};
static const __code uint8_t hardware_controls[4] = { 0xEE, 149, 147, 0 };

static void write_startup_controls(void) __naked
{
    __asm
        ; ROM 5038 copies generic source R3:R2:R1 to XDATA R6:R7,
        ; with byte count R4:R5. Source tag FF selects CODE space.
        mov r3, #0xff
        mov r2, #(_current_controls >> 8)
        mov r1, #_current_controls
        mov r6, #0xc6
        mov r7, #0xa0
        mov r4, #0
        mov r5, #8
        lcall 0x5038
        mov r2, #(_hardware_controls >> 8)
        mov r1, #_hardware_controls
        mov r6, #0xfe
        mov r7, #0x90
        mov r5, #4
        lcall 0x5038
        ret
    __endasm;
}

static const __code uint8_t ms2109_product_name[22] = {
    22, 3, 'M', 0, 'S', 0, '2', 0, '1', 0, '0', 0,
    '9', 0, '-', 0, 'P', 0, 'r', 0, 'o', 0
};

static void repair_product_descriptor(void) __naked
{
    __asm
        ; Mask-ROM 5038 copies generic source R3:R2:R1 to XDATA R6:R7,
        ; with byte count R4:R5. This is the same helper used by 6345.
        mov r3, #0xff
        mov r2, #(_ms2109_product_name >> 8)
        mov r1, #_ms2109_product_name
        mov r6, #0xc6
        mov r7, #0x36
        mov r4, #0
        mov r5, #22
        lcall 0x5038
        ret
    __endasm;
}

static void set_bt709_matrices(void) __naked
{
    __asm
        mov dptr, #0xc2a4
        lcall matrix_record
        mov dptr, #0xc43b
        ljmp matrix_record
    matrix_record:
        movx a, @dptr
        cjne a, #0x06, matrix_done
        inc dptr
        movx a, @dptr
        cjne a, #0x24, matrix_done
        inc dptr
        movx a, @dptr
        cjne a, #0x0d, matrix_done
        inc dptr
        movx a, @dptr
        cjne a, #0x01, matrix_done
        inc dptr
        movx a, @dptr
        cjne a, #0x01, matrix_done
        inc dptr
        movx a, @dptr
        cjne a, #0x04, matrix_done
        mov a, #0x01
        movx @dptr, a
    matrix_done:
        ret
    __endasm;
}

void apply_startup_profile(uint8_t callback_stage)
{
    if (callback_stage == 1) {
        write_startup_controls();
    } else if (callback_stage == 2) {
        XDATA8(0xC4C5) = 2;
        XDATA8(0xC4C9) = 0x80;
        XDATA8(0xC4CA) = 0xBB;
        XDATA8(0xC4CB) = 0;
        XDATA8(0xFE60) = 1;
        repair_product_descriptor();
    } else {
        return;
    }

    set_bt709_matrices();
}
