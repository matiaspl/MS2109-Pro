/* C-callable bridge target for the fixed CC00 ROM callback entry. */
#include <stdint.h>

extern void overlay_callback_c(uint8_t command);

void overlay_entry_impl(void) __naked
{
    __asm
        ; The normal-loop ROM path is bank zero. Preserve the ROM-visible
        ; register state while SDCC uses bank-zero R0-R7 for the C callback.
        push 0xe0
        push 0xf0
        push 0x82
        push 0x83
        push 0xd0
        push 0x00
        push 0x01
        push 0x02
        push 0x03
        push 0x04
        push 0x05
        push 0x06
        push 0x07
        mov dpl, r7
        lcall _overlay_callback_c
        pop 0x07
        pop 0x06
        pop 0x05
        pop 0x04
        pop 0x03
        pop 0x02
        pop 0x01
        pop 0x00
        pop 0xd0
        pop 0x83
        pop 0x82
        pop 0xf0
        pop 0xe0
        ret
    __endasm;
}
