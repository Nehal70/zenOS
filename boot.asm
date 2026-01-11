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
              
_start: 
              mov rsp, stack_top ; set up stack pointer
              cld ; clear direction flag (C code expects this)
              
              extern kernel_main
              call kernel_main ; jump to our C code
              
              ; if kernel_main returns, halt the CPU
              cli
.hang:
              hlt
              jmp .hang
              
              ; stack memory - C functions need this
              section .bss
              align 16
              
stack_bottom: 
              resb 16384 ; 16KB stack
stack_top: 
              