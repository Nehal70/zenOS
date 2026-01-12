// interrupts.h - interrupt handler declarations
// C function declarations for interrupt handlers

#ifndef INTERRUPTS_H
#define INTERRUPTS_H

#include <stdint.h>

// interrupt numbers after PIC remapping (IRQ 0-7 → 32-39)
#define IRQ0_TIMER     32
#define IRQ1_KEYBOARD  33
#define IRQ2_SLAVE_PIC 34
#define IRQ3_COM2      35
#define IRQ4_COM1      36
#define IRQ5_LPT2      37
#define IRQ6_FLOPPY    38
#define IRQ7_LPT1      39

// PIC ports
#define PIC1_COMMAND    0x20
#define PIC1_DATA       0x21
#define PIC2_COMMAND    0xA0
#define PIC2_DATA       0xA1

// PIC commands
#define PIC_EOI         0x20    // End of Interrupt
#define PIC_ICW1        0x11    // Initialize command word 1
#define PIC_ICW4        0x01    // Initialize command word 4

// function declarations
void interrupts_init(void);
void pic_remap(uint8_t offset);
void pic_send_eoi(uint8_t irq);
void pic_disable(void);
void pic_enable_irq(uint8_t irq);
void pic_disable_irq(uint8_t irq);

// interrupt handler functions (called from assembly stubs)
void keyboard_interrupt_handler(void);
void timer_interrupt_handler(void);

// assembly stubs (defined in interrupts.asm)
extern void irq0_handler(void);
extern void irq1_handler(void);
extern void irq2_handler(void);
extern void irq3_handler(void);
extern void irq4_handler(void);
extern void irq5_handler(void);
extern void irq6_handler(void);
extern void irq7_handler(void);

#endif // INTERRUPTS_H
