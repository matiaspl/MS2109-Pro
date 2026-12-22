/* C translation of saved overlay routine CC20 and its compact CF5E table copy. */
#include <stdint.h>

#define XDATA8(address) \
    (*((volatile __xdata uint8_t *)(uint16_t)(address)))

__sfr __at (0x93) irq_sfr_93;
__sfr __at (0xAE) irq_sfr_AE;
__sbit __at (0x19) long_header;
__sbit __at (0x80) irq_p0_0;

volatile __data __at (0x30) uint8_t irq_flags30;
volatile __data __at (0x32) uint8_t irq_flags32;
volatile __data __at (0x33) uint8_t irq_flags33;
extern volatile __data __at (0x36) uint8_t mode_selector;
extern volatile __data __at (0x37) uint8_t mode_state;
volatile __data __at (0x38) uint8_t irq_state38;
volatile __data __at (0x1B) uint8_t irq_saved_1b;
volatile __data __at (0x1C) uint8_t irq_saved_1c;
volatile __data __at (0x1D) uint8_t irq_saved_1d;
volatile __data __at (0x1E) uint8_t irq_saved_1e;
volatile __sfr __at (0xBC) irq_sfr_BC;
volatile __sfr __at (0xBD) irq_sfr_BD;
volatile __sfr __at (0xBE) irq_sfr_BE;
volatile __sfr __at (0xBF) irq_sfr_BF;
volatile __sfr __at (0x9E) irq_sfr_9E;
volatile __sfr __at (0x9F) irq_sfr_9F;

extern void service_pending_usb(void);
extern void guard_counter(void);
extern void rom_video_process(void);
extern void rom_video_hardware_init(void);

#include "rates.h"
static void emit_frame_registers(void)
{
    irq_sfr_AE = 0x0C;
    irq_sfr_AE = irq_flags30;
    irq_sfr_AE = irq_saved_1b;
    irq_sfr_AE = irq_saved_1c;
    irq_sfr_AE = irq_saved_1d;
    irq_sfr_AE = irq_saved_1e;
    guard_counter();
    irq_sfr_AE = irq_sfr_BC;
    irq_sfr_AE = irq_sfr_BD;
    irq_sfr_AE = irq_sfr_BE;
    irq_sfr_AE = irq_sfr_BF;
    irq_sfr_AE = irq_sfr_9E;
    irq_sfr_AE = irq_sfr_9F;
}

void irq_callback_c(void)
{
    uint8_t mailbox;

    if (irq_flags33 & 0x04) {
        irq_flags33 &= (uint8_t)~0x04;
        rom_video_process();
        publish_rates();
    }

    if (!(irq_flags32 & 8) || !long_header)
        return;

    service_pending_usb();
    if (irq_flags32 & 4) {
        irq_sfr_93 = 2;
        irq_p0_0 = 1;
    }
    irq_flags32 &= (uint8_t)~0x0C;

    irq_sfr_93 = 0x03;
    irq_p0_0 = 1;

    if (irq_flags30 & 0x02) {
        irq_flags30 &= (uint8_t)~0x02;
        if ((irq_flags30 & 0x40) || XDATA8(0xF1FC) != 0) {
            irq_flags30 &= (uint8_t)~0x40;
            XDATA8(0xF000) |= 0x02;
            XDATA8(0xF1FF) = 0;
            XDATA8(0xF1FC) = 1;
            rom_video_hardware_init();
            irq_state38 = 1;
        }

        guard_counter();
        irq_saved_1b = irq_sfr_BC;
        irq_saved_1c = irq_sfr_BD;
        irq_saved_1d = irq_sfr_BE;
        irq_saved_1e = irq_sfr_BF;
        irq_flags30 ^= 0x01;
    }

    if (irq_state38 && XDATA8(0xF1FB) == 3) {
        irq_state38 = 0;
        irq_flags30 |= 2;
    }

    mailbox = XDATA8(0xF1FA);
    if (mailbox != 0) {
        XDATA8(0xF1FA) = 1;
        irq_flags30 |= 0x40;
    }

    emit_frame_registers();
}
