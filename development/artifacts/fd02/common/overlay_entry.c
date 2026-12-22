/* Fixed CC00 entry. Keep the callback slots small for other ROM hooks. */

void overlay_entry(void) __naked
{
    __asm
        ljmp _overlay_entry_impl
    __endasm;
}

/* CC03..CC0D, below the reserved CC10 entry. Bound IRQ latency even if
 * the counter stops. Avoid the last 64 low-byte ticks before a carry.
 * Requires <64 ticks from final poll to final read, including RET. */
void guard_counter(void) __naked
{
    __asm
        mov r7,#16
00001$:
        mov a,0xbc
        add a,#64
        jnc 00002$
        djnz r7,00001$
00002$:
        ret
    __endasm;
}

/* CC0E..CC1F. Requires CC10 hook disabled. ROM 703C preserves ACC. */
void service_pending_usb(void) __naked
{
    __asm
        mov a,0x33
        jnb acc.0,00041$
        lcall 0x703c
00041$:
        jnb acc.1,00042$
        lcall 0x6ffc
00042$:
        anl 0x33,#0xfc
        ret
    __endasm;
}
