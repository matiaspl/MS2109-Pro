/*
 * C-callable wrappers for mask-ROM entries referenced by the saved overlay.
 * The built-in ROM remains external to the EEPROM image.
 */
#include <stdint.h>
#include <mcs51/8051.h>
#include "rom_services.h"

volatile __xdata __at (0xDE00) uint8_t rom_math_args[5];
volatile __xdata __at (0xDE0A) uint8_t rom_command_arg;

/*
 * Recovered from overlay CODE 0xD26A/CF3A. ROM 0x52DD consumes DE00..DE04;
 * its R7/R6 results are written to FD3B/FD3C as the caller does.
 */
void rom_math_five_to_timing(void)
{
    __asm
        mov dptr, #0xde00
        movx a, @dptr
        mov r6, a
        inc dptr
        movx a, @dptr
        mov r7, a
        inc dptr
        movx a, @dptr
        mov r4, a
        inc dptr
        movx a, @dptr
        mov r5, a
        inc dptr
        movx a, @dptr
        mov r3, a
        lcall 0x52dd
        mov dptr, #0xfd3b
        mov a, r7
        movx @dptr, a
        inc dptr
        mov a, r6
        movx @dptr, a
    __endasm;
}

/* Recovered from overlay CODE 0xD299; the ROM command argument is DE0A. */
void rom_run_command(uint8_t command)
{
    rom_command_arg = command;
    __asm
        lcall 0x69fb
    __endasm;
}

/* Leaf calls recovered from overlay CODE 0xD27F, 0xD2AA and 0xD2AE. */
void rom_video_mode_reset(void)
{
    __asm
        lcall 0x603c
    __endasm;
}

/* Fixed mask-ROM entries called from overlay helpers at D2A6 and CC1B. */
void rom_video_apply_timing(void)
{
    __asm
        lcall 0x5884
    __endasm;
}

void rom_video_load_default_table(void)
{
    __asm
        lcall 0x6345
    __endasm;
}

void rom_video_hardware_init(void)
{
    __asm
        lcall 0x48e6
    __endasm;
}

void rom_video_process(void)
{
    __asm
        lcall 0x6069
    __endasm;
}
