              ; boot.asm - kernel entry point
              ; QEMU loads this directly and jumps to _start, which sets up the stack and calls our C code
              
              ; multiboot header - tells QEMU this is a valid kernel (Multiboot v1, simpler than v2)
              section .multiboot_header
              align 4
header_start: 
              dd 0x1BADB002 ; magic number (Multiboot v1)
              dd 0x00000000 ; flags (no special features needed)
              dd -(0x1BADB002 + 0x00000000) ; checksum (magic + flags + checksum = 0)
header_end: 
              
              ; entry point - QEMU jumps here
              section .text
              global _start
              
              ; mark stack as non-executable (fixes linker warning)
              section .note.GNU-stack,"",@progbits
              
_start: 
              mov esp, stack_top ; set up stack pointer (32-bit register)
              cld ; clear direction flag (C code expects this)
              
              ; initialize IDT before enabling interrupts
              extern idt_init
              call idt_init
              
              extern kernel_main
              call kernel_main ; jump to our C code
              
              ; if kernel_main returns, halt the CPU
              cli
.hang:
              hlt
              jmp .hang
              
              ; stack memory - C functions need this
              section .bss
              align 4
              
stack_bottom: 
              resb 16384 ; 16KB stack
stack_top: 
              