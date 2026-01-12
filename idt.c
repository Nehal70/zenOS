// idt.c - Interrupt Descriptor Table implementation
// sets up IDT structure and provides functions to register interrupt handlers

#include "idt.h"

// the actual IDT (array of 256 entries)
static struct idt_entry idt[IDT_SIZE];

// IDT descriptor for lidt instruction
static struct idt_descriptor idt_desc;

// initialize IDT - set all entries to zero
void idt_init(void) {
    // zero out all IDT entries
    for (int i = 0; i < IDT_SIZE; i++) {
        idt[i].offset_low = 0;
        idt[i].selector = 0;
        idt[i].reserved = 0;
        idt[i].flags = 0;
        idt[i].offset_high = 0;
    }
    
    // set up IDT descriptor
    idt_desc.limit = sizeof(idt) - 1;
    idt_desc.base = (uint32_t)&idt;
}

// set an IDT entry (register an interrupt handler)
void idt_set_entry(uint8_t num, uint32_t handler, uint16_t selector, uint8_t flags) {
    idt[num].offset_low = handler & 0xFFFF;           // lower 16 bits
    idt[num].offset_high = (handler >> 16) & 0xFFFF;  // upper 16 bits
    idt[num].selector = selector;                     // code segment (0x08 for kernel)
    idt[num].reserved = 0;
    idt[num].flags = flags | IDT_FLAG_PRESENT;        // mark as present
}

// load IDT using lidt instruction (must be called from assembly or inline asm)
void idt_load(void) {
    // inline assembly to execute lidt instruction
    asm volatile("lidt %0" : : "m" (idt_desc));
}
