/* Fixed CC20 entry used by the mask-ROM USB/video interrupt path. */
void irq_entry(void) __naked
{
    __asm
        ljmp _irq_callback_c
    __endasm;
}
/* Lab-only 1080p30. Step one horizontal clock every 128 output IRQs. */
void trace_irq(void) __naked
{
    __asm
        ; CC23
    step:
        mov dptr,#0xfd03
        movx a,@dptr
        cjne a,#9,done
        mov dptr,#0xfd02
        movx a,@dptr
        anl a,#0xfe
        cjne a,#0x42,done
        movx a,@dptr
        xrl a,#1
        movx @dptr,a
        mov a,r7
        jnb acc.7,save
        sjmp latch
        .ds 2
    done:
        ret

    irq40:
        mov dptr,#0xf006
        clr a
        movx @dptr,a
        mov 0x38,#1
        jnb 0x12,done
        mov dptr,#0xde10
        movx a,@dptr
        inc a
        movx @dptr,a
        anl a,#3
        jnz done
        inc dptr
        movx a,@dptr
        inc a
        movx @dptr,a
        mov r7,a
        anl a,#31
        jz step
    save:
        mov dptr,#0xfd02
        movx a,@dptr
        mov dph,#0xd8
        mov dpl,r7
        movx @dptr,a
        inc dph
        mov a,0xbd
        movx @dptr,a
        inc dph
        mov a,0xbe
        movx @dptr,a
        inc dph
        mov a,0xbf
        movx @dptr,a
        ret
    latch:
        mov dptr,#0xfd00
        mov a,#1
        movx @dptr,a
        sjmp save
    __endasm;
}
