// interrupts.c - interrupt handler implementations
// C code for handling interrupts (keyboard, timer, etc.)
// PIC (Programmable Interrupt Controller) setup

#include "interrupts.h"
#include "idt.h"
#include "keyboard.h"

// helper functions for I/O port access (must be defined before use)
static inline uint8_t inb(uint16_t port) {
    uint8_t result;
    asm volatile("inb %1, %0" : "=a" (result) : "Nd" (port));
    return result;
}

static inline void outb(uint16_t port, uint8_t value) {
    asm volatile("outb %0, %1" : : "a" (value), "Nd" (port));
}

// forward declarations for handler functions
void keyboard_interrupt_handler(void);
void timer_interrupt_handler(void);

// interrupt handler wrappers (called from assembly stubs)
// these route to the actual device handlers
void interrupt_handler_0(void) {
    timer_interrupt_handler();
}

void interrupt_handler_1(void) {
    keyboard_interrupt_handler();
}

void interrupt_handler_2(void) {
    // slave PIC cascade - usually nothing to do
}

void interrupt_handler_3(void) {
    // COM2 - not implemented
}

void interrupt_handler_4(void) {
    // COM1 - not implemented
}

void interrupt_handler_5(void) {
    // LPT2 - not implemented
}

void interrupt_handler_6(void) {
    // Floppy - not implemented
}

void interrupt_handler_7(void) {
    // LPT1 - not implemented
}

// remap PIC interrupts to avoid conflicts with CPU exceptions
// offset: where to remap IRQ 0-7 (usually 32)
void pic_remap(uint8_t offset) {
    // save interrupt masks
    uint8_t mask1 = inb(PIC1_DATA);
    uint8_t mask2 = inb(PIC2_DATA);
    
    // initialize master PIC
    outb(PIC1_COMMAND, PIC_ICW1);
    outb(PIC1_DATA, offset);              // ICW2: interrupt vector offset
    outb(PIC1_DATA, 0x04);                // ICW3: slave PIC on IRQ 2
    outb(PIC1_DATA, PIC_ICW4);
    
    // initialize slave PIC
    outb(PIC2_COMMAND, PIC_ICW1);
    outb(PIC2_DATA, offset + 8);          // ICW2: interrupt vector offset
    outb(PIC2_DATA, 0x02);                 // ICW3: cascade identity
    outb(PIC2_DATA, PIC_ICW4);
    
    // restore interrupt masks
    outb(PIC1_DATA, mask1);
    outb(PIC2_DATA, mask2);
}

// send End of Interrupt to PIC
void pic_send_eoi(uint8_t irq) {
    if (irq >= 8) {
        outb(PIC2_COMMAND, PIC_EOI);       // send EOI to slave PIC
    }
    outb(PIC1_COMMAND, PIC_EOI);          // send EOI to master PIC
}

// enable specific IRQ
void pic_enable_irq(uint8_t irq) {
    uint16_t port;
    uint8_t value;
    
    if (irq < 8) {
        port = PIC1_DATA;
    } else {
        port = PIC2_DATA;
        irq -= 8;
    }
    
    value = inb(port) & ~(1 << irq);      // clear bit to enable
    outb(port, value);
}

// disable specific IRQ
void pic_disable_irq(uint8_t irq) {
    uint16_t port;
    uint8_t value;
    
    if (irq < 8) {
        port = PIC1_DATA;
    } else {
        port = PIC2_DATA;
        irq -= 8;
    }
    
    value = inb(port) | (1 << irq);       // set bit to disable
    outb(port, value);
}

// disable all PIC interrupts
void pic_disable(void) {
    outb(PIC1_DATA, 0xFF);
    outb(PIC2_DATA, 0xFF);
}

// initialize interrupts: set up PIC and IDT entries
void interrupts_init(void) {
    // remap PIC: IRQ 0-7 → interrupts 32-39
    pic_remap(32);
    
    // register interrupt handlers in IDT
    idt_set_entry(IRQ0_TIMER, (uint32_t)irq0_handler, 0x08, 
                  IDT_FLAG_INTERRUPT_GATE | IDT_FLAG_RING0);
    idt_set_entry(IRQ1_KEYBOARD, (uint32_t)irq1_handler, 0x08,
                  IDT_FLAG_INTERRUPT_GATE | IDT_FLAG_RING0);
    idt_set_entry(IRQ2_SLAVE_PIC, (uint32_t)irq2_handler, 0x08,
                  IDT_FLAG_INTERRUPT_GATE | IDT_FLAG_RING0);
    idt_set_entry(IRQ3_COM2, (uint32_t)irq3_handler, 0x08,
                  IDT_FLAG_INTERRUPT_GATE | IDT_FLAG_RING0);
    idt_set_entry(IRQ4_COM1, (uint32_t)irq4_handler, 0x08,
                  IDT_FLAG_INTERRUPT_GATE | IDT_FLAG_RING0);
    idt_set_entry(IRQ5_LPT2, (uint32_t)irq5_handler, 0x08,
                  IDT_FLAG_INTERRUPT_GATE | IDT_FLAG_RING0);
    idt_set_entry(IRQ6_FLOPPY, (uint32_t)irq6_handler, 0x08,
                  IDT_FLAG_INTERRUPT_GATE | IDT_FLAG_RING0);
    idt_set_entry(IRQ7_LPT1, (uint32_t)irq7_handler, 0x08,
                  IDT_FLAG_INTERRUPT_GATE | IDT_FLAG_RING0);
    
    // enable keyboard interrupt
    pic_enable_irq(1);
    
    // load IDT
    idt_load();
    
    // enable interrupts (sti instruction)
    asm volatile("sti");
}

// timer interrupt handler (called from interrupt_handler_0)
void timer_interrupt_handler(void) {
    // send EOI
    pic_send_eoi(0);
    
    // timer logic goes here (for now, just acknowledge)
}

// keyboard interrupt handler (called from interrupt_handler_1)
void keyboard_interrupt_handler(void) {
    // read scan code from keyboard
    uint8_t scan_code = inb(0x60);
    
    // process scan code (will be implemented in keyboard.c)
    keyboard_process_scan_code(scan_code);
    
    // send EOI
    pic_send_eoi(1);
}
