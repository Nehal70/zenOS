// idt.h - Interrupt Descriptor Table definitions
// defines IDT structure and functions for setting up interrupt handlers

#ifndef IDT_H
#define IDT_H

#include <stdint.h>

// IDT entry structure (8 bytes on x86)
struct idt_entry {
    uint16_t offset_low;      // lower 16 bits of handler address
    uint16_t selector;        // code segment selector (kernel code segment)
    uint8_t  reserved;        // always 0
    uint8_t  flags;           // flags (present, DPL, type)
    uint16_t offset_high;     // upper 16 bits of handler address
} __attribute__((packed));

// IDT descriptor (used by lidt instruction)
struct idt_descriptor {
    uint16_t limit;           // size of IDT - 1
    uint32_t base;            // base address of IDT
} __attribute__((packed));

// IDT has 256 entries (one per possible interrupt)
#define IDT_SIZE 256

// flags for IDT entry
#define IDT_FLAG_PRESENT  0x80    // entry is present
#define IDT_FLAG_RING0    0x00    // ring 0 (kernel mode)
#define IDT_FLAG_RING3    0x60    // ring 3 (user mode)
#define IDT_FLAG_INTERRUPT_GATE 0x0E  // interrupt gate (32-bit)
#define IDT_FLAG_TRAP_GATE      0x0F  // trap gate (32-bit)

// function declarations
void idt_init(void);
void idt_set_entry(uint8_t num, uint32_t handler, uint16_t selector, uint8_t flags);
void idt_load(void);

#endif // IDT_H
