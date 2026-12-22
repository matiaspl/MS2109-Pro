/* Repack only the 506-byte MJPEG frame block. Preserve each ROM frame
 * index, dimensions, buffer sizes and 30 fps default. Offsets in bytes. */
static const __code uint32_t intervals[] = {
    166666,166833,200000,333333,333667,400000,416667,417083,666666,1000000,
    333333,400000,666666,1000000,
    166666,200000,333333,400000,666666
};
static const __code uint8_t layout[] = {
    12,7, 40,3, 40,3, 40,3, 8,8, 0,10,
    56,4, 56,4, 56,4, 56,4, 56,5
};
/* R6:R7 tracks the XDATA destination while DPTR reads CODE.
 * Keep all scratch in registers so SDCC cannot allocate EP0's IRAM. */
static void publish_rates(void) __naked
{
    __asm
        mov r6,#0xc0
        mov r7,#0xaa
        mov r2,#0x71
        mov r3,#0x82
        mov r0,#0
    next_row:
        mov dptr,#_layout
        mov a,r0
        movc a,@a+dptr
        mov r1,a
        inc r0
        mov a,r0
        movc a,@a+dptr
        inc r0
        mov r4,a
        rl a
        rl a
        add a,#26
        lcall store_byte
        mov dph,r2
        mov dpl,r3
        mov r5,#24
        lcall copy_bytes
        mov a,dpl
        add a,#22
        mov r3,a
        mov a,dph
        addc a,#0
        mov r2,a
        mov a,r4
        lcall store_byte
        mov a,r4
        rl a
        rl a
        mov r5,a
        mov dptr,#_intervals
        mov a,r1
        add a,dpl
        mov dpl,a
        clr a
        addc a,dph
        mov dph,a
        lcall copy_bytes
        cjne r0,#22,next_row
        ret
    copy_bytes:
        clr a
        movc a,@a+dptr
        inc dptr
        lcall store_byte
        djnz r5,copy_bytes
        ret
    store_byte:
        push dpl
        push dph
        mov dpl,r7
        mov dph,r6
        movx @dptr,a
        inc dptr
        mov r7,dpl
        mov r6,dph
        pop dph
        pop dpl
        ret
    __endasm;
}
