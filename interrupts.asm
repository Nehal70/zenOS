  ; interrupts.asm - low-level interrupt handlers
  ; assembly code that handles interrupt entry/exit and calls C handlers
  
  ; common interrupt handler stub
  ; saves CPU state, calls C handler, restores state, sends EOI
  %macro interrupt_handler_stub 1
  global irq%1_handler
irq%1_handler: 
  pusha ; save all general purpose registers
  push ds
  push es
  push fs
  push gs
  
  ; call C handler function
  extern interrupt_handler_%1
  call interrupt_handler_%1
  
  ; restore registers
  pop gs
  pop fs
  pop es
  pop ds
  popa
  
  iret ; return from interrupt
  %endmacro
  
  ; create handlers for IRQ 0-7
  interrupt_handler_stub 0
  interrupt_handler_stub 1
  interrupt_handler_stub 2
  interrupt_handler_stub 3
  interrupt_handler_stub 4
  interrupt_handler_stub 5
  interrupt_handler_stub 6
  interrupt_handler_stub 7
  