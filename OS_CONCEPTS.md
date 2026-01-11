# Understanding How to Build a Minimal OS for QEMU

## Table of Contents
1. [What is QEMU?](#what-is-qemu)
2. [How QEMU Works](#how-qemu-works)
3. [The Boot Process](#the-boot-process)
4. [What Files We Need](#what-files-we-need)
5. [How a Basic OS Works](#how-a-basic-os-works)
6. [The Complete Flow](#the-complete-flow)

---

## What is QEMU?

**QEMU (Quick Emulator)** is a virtualization/emulation tool that:
- **Emulates hardware**: Simulates a complete computer (CPU, RAM, disk, display, etc.)
- **Provides BIOS/UEFI**: Firmware that initializes hardware and finds bootable devices
- **Runs unmodified OS code**: Your OS code runs as if it were on real hardware
- **Provides isolation**: Your OS runs in a virtual machine, safe from crashing your real system
- **Enables testing**: You can test OS code without needing physical hardware

**What QEMU does NOT provide:**
- ❌ **Bootloader** - You need GRUB (or write your own)
- ❌ **Kernel** - You write this (that's the whole point!)
- ❌ **OS functionality** - You build this

### What QEMU Provides to Your OS

When QEMU starts, it provides your OS with:

1. **CPU**: An x86_64 processor (or whatever architecture you choose)
2. **RAM**: Virtual memory (e.g., 128MB, 512MB, etc.)
3. **BIOS/UEFI**: Firmware that initializes hardware
4. **Boot Device**: A virtual CD-ROM, hard disk, or floppy
5. **VGA Display**: Text mode (80x25 characters) at memory address `0xB8000`
6. **Interrupts**: Timer, keyboard, and other hardware interrupts
7. **I/O Ports**: Access to hardware registers

### How QEMU is Run

```bash
qemu-system-x86_64 -cdrom myos.iso -m 128M
```

**Command breakdown:**
- `qemu-system-x86_64`: Run QEMU for x86_64 architecture
- `-cdrom myos.iso`: Boot from this ISO file (like inserting a CD)
- `-m 128M`: Give the virtual machine 128MB of RAM

**Other useful QEMU options:**
- `-serial stdio`: Redirect serial output to terminal (useful for debugging)
- `-monitor stdio`: Access QEMU monitor (for debugging)
- `-no-reboot`: Don't reboot on crash (just exit)
- `-d int`: Log interrupts (for debugging)

---

## Who Writes What? (Important!)

```
┌─────────────────────────────────────────────────────────┐
│ QEMU provides (already done, you don't write this):    │
│  • Virtual CPU, RAM, disk, display                      │
│  • BIOS/UEFI firmware                                   │
└─────────────────────────────────────────────────────────┘
                          ↓
┌─────────────────────────────────────────────────────────┐
│ GRUB bootloader (already written, you USE it):          │
│  • Loads your kernel from disk                          │
│  • Sets up CPU for your kernel                          │
│  • Jumps to your kernel entry point                     │
└─────────────────────────────────────────────────────────┘
                          ↓
┌─────────────────────────────────────────────────────────┐
│ YOU write (this is your OS!):                           │
│  • boot.asm - Kernel entry point (where GRUB jumps to)  │
│  • kernel.c - Your actual OS logic                      │
│  • grub.cfg - Tells GRUB which file is your kernel      │
└─────────────────────────────────────────────────────────┘
```

**Key Point:** `boot.asm` is NOT a bootloader. It's the entry point of YOUR kernel - the first code YOU write that runs. GRUB (the bootloader) loads your kernel and jumps to `boot.asm`.

### Why Do We Need `boot.asm` If QEMU/BIOS/GRUB Already Boot?

**The boot chain is:**
1. QEMU starts → BIOS runs (QEMU provides this)
2. BIOS finds bootable device → loads GRUB (GRUB is already written)
3. GRUB loads your kernel → **but where does it jump to?**
4. **`boot.asm` is that jump target** - it's YOUR kernel's entry point

**Think of it like this:**
- QEMU/BIOS: "I'll start the computer and find something to boot"
- GRUB: "I'll load the kernel file, but I need to know where to start executing it"
- **`boot.asm`**: "I'm the entry point! GRUB jumps here, I set up the stack, then call your C code"

**Without `boot.asm`:**
- GRUB loads your kernel but doesn't know where to start
- No stack is set up (C code needs a stack to work)
- Your C code can't run (functions need stack for local variables)

**With `boot.asm`:**
- GRUB knows where to jump (Multiboot header tells it)
- Stack is set up properly
- Your C `kernel_main()` can run normally

**Analogy:** If GRUB is the delivery truck that brings your package (kernel) to your house, `boot.asm` is your front door - it's where the delivery happens, and it's the entry point to your house (kernel).

### Is `boot.asm` Like the "First 512 Bytes" Boot Sector?

**Short answer: No, but there's a similarity.**

There are **two different approaches** to booting an OS:

#### Approach 1: Traditional Boot Sector (What you're thinking of)
```
┌─────────────────────────────────────┐
│ First 512 bytes of disk:            │
│  • Boot sector code (YOUR code)     │
│  • Loads rest of kernel from disk   │
│  • Sets up CPU, jumps to kernel     │
│  • Limited to 512 bytes!            │
└─────────────────────────────────────┘
```

**In this approach:**
- YOU write a bootloader in the first 512 bytes
- This bootloader loads your kernel from disk
- The bootloader is part of YOUR OS code
- You have to fit everything in 512 bytes (very tight!)

**Example:** Old DOS, early Linux, many hobby OSes

#### Approach 2: Multiboot2/GRUB (What we're using)
```
┌─────────────────────────────────────┐
│ GRUB (already written bootloader):  │
│  • Loads your kernel.bin from disk  │
│  • Sets up CPU for you              │
│  • Jumps to your kernel entry point │
└─────────────────────────────────────┘
              ↓
┌─────────────────────────────────────┐
│ boot.asm (YOUR kernel entry point):  │
│  • Sets up stack                    │
│  • Calls kernel_main()              │
│  • NOT a bootloader!                │
└─────────────────────────────────────┘
```

**In this approach:**
- GRUB (already written) is the bootloader
- GRUB loads your entire kernel into memory
- `boot.asm` is just the entry point of YOUR kernel
- No 512-byte limit!

**Key Differences:**

| Traditional Boot Sector | Multiboot2/GRUB |
|------------------------|-----------------|
| YOU write bootloader (512 bytes) | GRUB is bootloader (already written) |
| Bootloader loads kernel | GRUB loads kernel |
| Bootloader is part of your OS | Bootloader is separate tool |
| Very limited space | No space limit |
| More complex | Simpler for beginners |

**The Similarity:**
- Both are the "first code that runs" in your OS
- Both set up the environment for your kernel
- Both are entry points

**The Difference:**
- Boot sector: YOU write the bootloader that loads the kernel
- `boot.asm`: GRUB loads the kernel, `boot.asm` is just where it starts

**Why use Multiboot2/GRUB?**
- Much easier for beginners
- No 512-byte limit
- GRUB handles file systems, disk reading, etc.
- You focus on kernel logic, not bootloader code
- Standard approach used by Linux, BSD, etc.

**Could we write our own boot sector instead?**
Yes! But it's more complex:
- Write bootloader in first 512 bytes
- Bootloader must load kernel from disk
- Handle file systems, disk I/O
- Fit everything in 512 bytes
- More assembly code needed

For a "Hello World" OS, Multiboot2/GRUB is much simpler. You can always write your own bootloader later!

### Why Can't We Just Load a C File Directly? Why Do We Need `boot.asm`?

**Great question!** You might think: "If GRUB loads the kernel, why not just have it jump directly to a C function?"

**The problem: C code has requirements that aren't met yet!**

#### What C Code Needs (That GRUB Doesn't Provide)

1. **A Stack**
   - C functions use the stack for:
     - Local variables
     - Function parameters
     - Return addresses
     - Temporary values
   - **Without a stack, C code crashes immediately**
   - Example: `int x = 5;` needs stack space

2. **Proper CPU State**
   - C code expects certain CPU flags set correctly
   - Direction flag (for string operations)
   - Interrupts might need to be disabled initially
   - Registers in expected state

3. **Multiboot Header Location**
   - GRUB needs to find the Multiboot header in the first 8KB
   - Must be at exact memory location
   - C compiler doesn't know about this requirement
   - Assembly gives us precise control

4. **Entry Point**
   - GRUB needs to know WHERE to jump
   - C compilers generate `main()` but GRUB doesn't know about C conventions
   - We need a known entry point (`_start`)

#### What Happens If We Try to Run C Directly?

```c
// kernel.c
void kernel_main(void) {
    int x = 5;  // ❌ Needs stack - CRASH!
    char buffer[100];  // ❌ Needs stack - CRASH!
    // Can't even get here!
}
```

**Without `boot.asm`:**
- GRUB loads kernel and jumps... somewhere?
- No stack → first local variable → **CRASH**
- CPU might be in wrong state
- No way to set up environment

**With `boot.asm`:**
```asm
_start:
    mov rsp, stack_top    ; ✅ Set up stack
    cld                    ; ✅ Set CPU flags
    call kernel_main       ; ✅ Now C code can run!
```

#### The Bridge Analogy

Think of it like this:

```
GRUB's World          boot.asm Bridge          C Code's World
─────────────────     ────────────────     ──────────────────
• No stack            • Creates stack        • Uses stack
• Unknown state       • Sets up CPU          • Assumes setup
• Jumps to _start     • Calls kernel_main    • Runs normally
```

**`boot.asm` is the bridge** that:
- Takes GRUB's environment
- Sets up what C needs
- Transfers control to C code

#### Could We Write Everything in C?

**Technically, you could write a minimal C entry point, but:**

1. **You'd still need assembly for:**
   - Setting stack pointer (requires direct register access)
   - Multiboot header (must be at exact location)
   - CPU state setup

2. **GCC inline assembly is messy:**
   ```c
   void _start(void) {
       asm("mov $stack_top, %rsp");  // Still assembly!
       asm("cld");
       kernel_main();
   }
   ```
   This is basically `boot.asm` written in C with inline assembly!

3. **Linker issues:**
   - C compilers expect `main()` to be called by a runtime
   - We need `_start` as the entry point
   - Linker script needs to know entry point

#### The Minimal `boot.asm` We Need

Our `boot.asm` is actually very small - it just does the minimum:

```asm
; 1. Multiboot header (tells GRUB this is valid)
multiboot_header:
    ; ... header data ...

; 2. Entry point (where GRUB jumps)
_start:
    mov rsp, stack_top    ; Set up stack
    cld                    ; Clear direction flag
    call kernel_main       ; Call C code
    hlt                    ; Halt if C code returns

; 3. Stack space
stack_bottom:
    resb 16384            ; 16KB stack
stack_top:
```

**That's it!** Just:
- Header for GRUB
- Stack setup
- Call to C code
- Stack memory

#### Why Not Pure C?

Even if we used inline assembly in C, we'd still need:
- Assembly for stack setup (can't do it in pure C)
- Assembly for Multiboot header placement
- Linker script to set entry point

**So we might as well use a small assembly file** - it's cleaner and more standard.

#### Summary

**We need `boot.asm` because:**
1. ✅ C code **requires a stack** (GRUB doesn't set one up)
2. ✅ C code **assumes CPU is set up** (flags, state)
3. ✅ GRUB needs **Multiboot header at exact location** (assembly gives control)
4. ✅ GRUB needs **known entry point** (`_start`, not `main()`)
5. ✅ **Bridge between GRUB's world and C's world**

**Without `boot.asm`:**
- C code crashes immediately (no stack)
- GRUB doesn't know where to jump
- No way to set up environment

**With `boot.asm`:**
- Stack is ready
- CPU is configured
- C code runs normally
- Clean separation of concerns

**Think of `boot.asm` as the "runtime setup"** that C normally gets from an operating system, but since we ARE the OS, we have to provide it ourselves!

---

## What Exactly Goes in `boot.asm`? (Detailed Breakdown)

Now that we understand WHY we need `boot.asm`, let's see WHAT it should contain.

### Responsibilities of `boot.asm`

`boot.asm` has **three main responsibilities**:

1. **Multiboot2 Header** - Tell GRUB this is a valid kernel
2. **Entry Point Setup** - Set up environment for C code
3. **Stack Memory** - Provide memory for the stack

Let's break down each part:

---

### 1. Multiboot2 Header

**Purpose:** GRUB needs to recognize your kernel as Multiboot2-compliant

**What it contains:**
- Magic number (`0xe85250d6`) - identifies Multiboot2
- Architecture (0 = x86)
- Header length
- Checksum (validates header integrity)
- End tag (marks end of header)

**Why it's needed:**
- Without it, GRUB won't load your kernel
- Must be in first 8KB of kernel
- Assembly gives precise control over placement

**Code structure:**
```asm
section .multiboot_header
align 8
header_start:
    dd 0xe85250d6                ; Multiboot2 magic number
    dd 0                          ; Architecture (0 = x86)
    dd header_end - header_start   ; Header length
    dd 0x100000000 - (0xe85250d6 + 0 + (header_end - header_start)) ; Checksum
    
    ; End tag
    dw 0    ; Type
    dw 0    ; Flags
    dd 8    ; Size
header_end:
```

---

### 2. Entry Point Setup

**Purpose:** Set up the environment so C code can run

**What it does:**
- Sets up stack pointer (RSP register)
- Configures CPU flags
- Calls your C `kernel_main()` function
- Handles return (if kernel_main returns, halt)

**Why each part:**

**Stack Pointer Setup:**
```asm
mov rsp, stack_top
```
- C functions need stack for local variables
- Without this, first C function call crashes
- Points to top of our stack memory

**CPU Flags:**
```asm
cld    ; Clear Direction Flag
```
- Direction flag affects string operations
- C code assumes it's cleared
- Prevents bugs in string handling

**Call C Code:**
```asm
extern kernel_main
call kernel_main
```
- `extern` tells assembler `kernel_main` is defined elsewhere (in C)
- `call` jumps to C function
- C code now runs with proper environment

**Halt on Return:**
```asm
cli    ; Clear interrupts (disable)
.hang:
    hlt    ; Halt CPU
    jmp .hang    ; Loop forever (in case of wake)
```
- If `kernel_main()` returns, we halt
- OS shouldn't "exit" - it runs forever
- Infinite loop prevents undefined behavior

**Complete entry point:**
```asm
section .text
global _start    ; Export _start so linker/GRUB can find it
_start:
    mov rsp, stack_top    ; Set up stack
    cld                    ; Clear direction flag
    extern kernel_main     ; Declare C function
    call kernel_main       ; Call C code
    
    ; If kernel_main returns, halt
    cli                    ; Disable interrupts
.hang:
    hlt                    ; Halt CPU
    jmp .hang             ; Loop forever
```

---

### 3. Stack Memory

**Purpose:** Provide memory space for the stack

**What it is:**
- A block of uninitialized memory (BSS section)
- Stack grows downward (from high address to low)
- We point RSP to the top (end) of this memory

**Why needed:**
- Stack needs actual RAM to use
- Can't use uninitialized memory (might be garbage)
- Must be aligned (16-byte alignment for x86_64)

**Code:**
```asm
section .bss
align 16    ; 16-byte alignment (x86_64 requirement)
stack_bottom:
    resb 16384    ; Reserve 16KB of memory
stack_top:        ; Label at end (top of stack)
```

**How it works:**
- `stack_bottom`: Start of stack memory
- `resb 16384`: Reserve 16,384 bytes (16KB)
- `stack_top`: End of stack memory (where RSP points)
- Stack grows DOWN from `stack_top` toward `stack_bottom`

**Why 16KB?**
- Enough for simple OS
- Can be larger if needed
- Small enough to not waste memory

---

### Complete `boot.asm` Structure

Here's what the complete file looks like:

```asm
; ============================================
; boot.asm - Kernel Entry Point
; ============================================

; --------------------------------------------
; 1. MULTIBOOT2 HEADER
; --------------------------------------------
section .multiboot_header
align 8
header_start:
    dd 0xe85250d6                ; Multiboot2 magic number
    dd 0                          ; Architecture (0 = x86)
    dd header_end - header_start  ; Header length
    dd 0x100000000 - (0xe85250d6 + 0 + (header_end - header_start)) ; Checksum
    
    ; End tag
    dw 0    ; Type
    dw 0    ; Flags
    dd 8    ; Size
header_end:

; --------------------------------------------
; 2. ENTRY POINT (Code)
; --------------------------------------------
section .text
global _start    ; Export entry point
_start:
    ; Set up stack pointer
    mov rsp, stack_top
    
    ; Clear direction flag (for string operations)
    cld
    
    ; Call C kernel main function
    extern kernel_main
    call kernel_main
    
    ; If kernel_main returns, halt the CPU
    cli    ; Disable interrupts
.hang:
    hlt    ; Halt CPU
    jmp .hang    ; Loop forever (in case CPU wakes)

; --------------------------------------------
; 3. STACK MEMORY (Uninitialized Data)
; --------------------------------------------
section .bss
align 16    ; 16-byte alignment for x86_64
stack_bottom:
    resb 16384    ; Reserve 16KB for stack
stack_top:        ; Top of stack (where RSP points)
```

---

### Section Breakdown

**`.multiboot_header` section:**
- Contains Multiboot2 header
- Linker places this in first 8KB
- GRUB reads this to validate kernel

**`.text` section:**
- Contains executable code
- Entry point (`_start`) is here
- This is the code that runs

**`.bss` section:**
- "Block Started by Symbol"
- Uninitialized data (all zeros)
- Stack memory goes here
- Doesn't take space in binary (just reserves it)

---

### What `boot.asm` Does NOT Do

**It does NOT:**
- ❌ Load kernel from disk (GRUB does this)
- ❌ Initialize hardware (we'll do this in C later)
- ❌ Set up paging/memory management (we'll add this later)
- ❌ Handle interrupts (we'll add this later)
- ❌ Do any "OS" functionality (that's in `kernel.c`)

**It ONLY:**
- ✅ Provides Multiboot header
- ✅ Sets up stack
- ✅ Calls C code
- ✅ Provides stack memory

**Everything else is in `kernel.c`!**

---

### Why So Simple?

For a "Hello World" OS, `boot.asm` is minimal because:
- GRUB handles bootloading
- We don't need complex setup yet
- C code handles the rest

**As we add features, we might add to `boot.asm`:**
- GDT setup (for segmentation)
- IDT setup (for interrupts)
- Paging setup (for memory management)
- But for now, keep it simple!

---

### Summary: `boot.asm` Responsibilities

| Responsibility | What It Does | Why Needed |
|----------------|--------------|------------|
| **Multiboot Header** | Identifies kernel to GRUB | GRUB won't load without it |
| **Stack Setup** | Sets RSP register | C code needs stack |
| **CPU Flags** | Clears direction flag | C string ops assume this |
| **Call C Code** | Jumps to `kernel_main()` | Transfers control to C |
| **Stack Memory** | Reserves 16KB RAM | Provides space for stack |
| **Halt Handler** | Stops CPU if C returns | Prevents undefined behavior |

**That's it!** `boot.asm` is just a small bridge between GRUB and your C code.

---

## The Boot Process

Understanding how a computer boots is crucial:

### 1. Power-On / QEMU Start
- CPU starts executing at a specific address (usually `0xFFFFFFF0` in real mode)
- **BIOS/UEFI firmware takes control** (provided by QEMU, not written by us)

### 2. BIOS/UEFI Initialization
- Detects hardware (RAM, disks, etc.)
- Looks for a bootable device (CD, USB, hard disk)
- Loads the **bootloader** from the boot device

### 3. Bootloader (GRUB - we USE it, don't WRITE it)
- **GRUB** (Grand Unified Bootloader) is a program that:
  - Understands file systems
  - Can load kernel files
  - Sets up the system for the kernel
  - **Transfers control to YOUR kernel**
- **We don't write GRUB** - it's already written and included in our ISO
- GRUB reads `grub.cfg` to know which file is your kernel

### 4. Kernel Entry (This is where YOUR code starts!)
- GRUB loads your `kernel.bin` into memory (usually at 1MB)
- GRUB jumps to the entry point defined in your Multiboot header
- **This entry point is in `boot.asm`** - the first code YOU wrote that runs
- `boot.asm` sets up stack and calls your C `kernel_main()`

### 5. Your Kernel Runs
- Your code (`kernel.c`) takes control
- You can now write to screen, handle interrupts, manage memory, etc.

**Key Point:** QEMU provides hardware + BIOS. GRUB is the bootloader (we use it). `boot.asm` is YOUR kernel's entry point - the first code YOU write that actually runs.

---

## What Files We Need

Here's what we'll create and why:

### 1. `boot.asm` - Kernel Entry Point (NOT a bootloader!)
**Purpose**: The first code that runs when GRUB transfers control to YOUR kernel

**Important Distinction:**
- **GRUB is the bootloader** (we use it, we don't write it)
- **boot.asm is YOUR kernel's entry point** (the first code YOU write that runs)

**What it does:**
- Defines **Multiboot2 header** (tells GRUB this is a valid kernel)
- Sets up the **stack pointer** (needed for function calls)
- Calls your C kernel's `main()` function
- Provides a **stack** (memory for local variables)

**Why Assembly?**
- We need precise control over CPU state
- Stack setup must happen before C code can run
- Multiboot header must be at exact memory location

**Why do we need this if QEMU/BIOS/GRUB already boot?**
- QEMU provides hardware + BIOS
- BIOS finds and loads GRUB (the bootloader)
- GRUB loads YOUR kernel and jumps to it
- **boot.asm is where GRUB jumps to** - it's the entry point of YOUR code
- Without it, GRUB wouldn't know where to start your kernel, and you'd have no stack for C functions

### 2. `kernel.c` - Main Kernel Code
**Purpose**: Your actual OS logic (written in C for readability)

**What it does:**
- Implements **terminal output** (writing text to screen)
- Can eventually handle interrupts, memory, processes, etc.

**Why C?**
- Much easier to write than assembly
- Can use functions, variables, structures
- Can be compiled to machine code

### 3. `linker.ld` - Linker Script
**Purpose**: Tells the linker how to arrange code in memory

**What it does:**
- Places boot code at specific address (1MB - standard for kernels)
- Organizes sections: `.text` (code), `.data` (variables), `.bss` (uninitialized data)
- Ensures Multiboot header is in first 8KB (GRUB requirement)

**Why needed?**
- Without it, code might be placed at wrong addresses
- GRUB expects kernel at specific location
- Memory layout is critical for OS

### 4. `grub.cfg` - GRUB Configuration
**Purpose**: Tells GRUB how to boot your kernel

**What it does:**
- Defines menu entry
- Specifies which file is your kernel
- Sets boot options

**Why needed?**
- GRUB needs to know what to load
- Without it, GRUB won't know your kernel exists

### 5. `Makefile` - Build System
**Purpose**: Automates the build process

**What it does:**
- Assembles `boot.asm` → `boot.o`
- Compiles `kernel.c` → `kernel.o`
- Links everything → `kernel.bin`
- Creates ISO with GRUB → `zenos.iso`

**Why needed?**
- Multiple steps to build an OS
- Ensures correct order and flags
- Makes building easy: just type `make`

---

## How a Basic OS Works

### Memory Layout

```
0x00000000 - 0x000003FF: Interrupt Vector Table (IVT)
0x00000400 - 0x000004FF: BIOS Data Area
0x00000500 - 0x0009FFFF: Free (conventional memory)
0x000A0000 - 0x000BFFFF: Video RAM (VGA text mode at 0xB8000)
0x000C0000 - 0x000FFFFF: BIOS ROM
0x00100000 - 0xFFFFFFFF: Extended memory (your kernel loads here)
```

**Your kernel:**
- Loads at **1MB (0x00100000)** - standard location
- Has code, data, and stack sections
- Can access VGA at **0xB8000** for text output

### VGA Text Mode

**How text appears on screen:**
- VGA controller maps memory address `0xB8000` to screen
- Each character takes 2 bytes:
  - Byte 1: Character code (ASCII)
  - Byte 2: Color (foreground + background)
- Screen is 80 columns × 25 rows = 2000 characters
- Writing to `0xB8000 + (row * 80 + col) * 2` displays a character

**Example:**
```c
// Write 'A' at position (0, 0) with white on black
uint16_t* vga = (uint16_t*) 0xB8000;
vga[0] = 'A' | (0x07 << 8);  // 0x07 = white on black
```

### CPU Modes

**Real Mode (16-bit):**
- Original x86 mode
- 1MB address space
- BIOS runs in this mode

**Protected Mode (32-bit):**
- Modern 32-bit mode
- 4GB address space
- Memory protection

**Long Mode (64-bit):**
- 64-bit mode
- Huge address space
- We'll use this for our OS

### Interrupts

**What are interrupts?**
- Hardware signals that pause current code
- CPU jumps to interrupt handler
- Handler processes event, then returns

**Common interrupts:**
- **Timer (IRQ 0)**: Fires periodically (for multitasking)
- **Keyboard (IRQ 1)**: Key pressed/released
- **System calls**: Software interrupts (for syscalls)

**Interrupt Descriptor Table (IDT):**
- Table of function pointers
- CPU uses it to find interrupt handlers
- We'll set this up later

---

## The Complete Flow

### Building the OS

```
1. boot.asm → [NASM assembler] → boot.o
2. kernel.c → [GCC compiler] → kernel.o
3. boot.o + kernel.o + linker.ld → [LD linker] → kernel.bin
4. kernel.bin + grub.cfg → [GRUB tools] → zenos.iso
```

### Running the OS

```
1. You: qemu-system-x86_64 -cdrom zenos.iso
2. QEMU: Starts virtual machine, runs BIOS
3. BIOS: Finds bootable device (ISO), loads GRUB
4. GRUB: Reads grub.cfg, finds kernel.bin, loads it at 1MB
5. GRUB: Jumps to kernel entry point (boot.asm)
6. boot.asm: Sets up stack, calls kernel_main()
7. kernel.c: kernel_main() runs, writes "Hello World" to VGA
8. You: See text on QEMU screen!
```

### What Happens in Memory

```
Memory Address    Contents
─────────────────────────────────────
0x00000000        BIOS code
0x000B8000        VGA text buffer (your output goes here)
0x00100000        Your kernel starts here
                  ├─ Multiboot header (first 8KB)
                  ├─ .text section (your code)
                  ├─ .data section (initialized variables)
                  └─ .bss section (uninitialized data + stack)
```

---

## Key Concepts Summary

1. **QEMU = Virtual Computer**: Provides hardware + BIOS for your OS to run on
   - Does NOT provide bootloader or kernel (that's what you write!)

2. **Boot Process**: QEMU/BIOS → GRUB (bootloader) → Your Kernel (`boot.asm`) → Your Code (`kernel.c`)

3. **Who writes what?**
   - **QEMU**: Hardware + BIOS (already done)
   - **GRUB**: Bootloader (already written, we use it)
   - **You**: Kernel entry point (`boot.asm`) + Kernel logic (`kernel.c`)

4. **Multiboot2**: Standard that lets GRUB load your kernel easily

5. **VGA Text Mode**: Write to memory address `0xB8000` to display text

6. **Linker Script**: Controls where code is placed in memory

7. **Stack**: Memory for function calls and local variables (must be set up first)

8. **Assembly vs C**: 
   - Assembly (`boot.asm`): Precise control, stack setup, kernel entry point
   - C (`kernel.c`): Main logic, easier to write and maintain

9. **Why `boot.asm`?**: GRUB needs somewhere to jump to when it loads your kernel. `boot.asm` is that entry point - it sets up the environment so your C code can run.

---

## What We'll Code (Step by Step)

### Phase 1: Hello World (What we'll build first)

1. **boot.asm**:
   - Multiboot2 header (so GRUB recognizes it)
   - Stack setup
   - Call to kernel_main()

2. **kernel.c**:
   - Terminal functions (clear, write character, write string)
   - kernel_main() that prints "Hello World"

3. **linker.ld**:
   - Place kernel at 1MB
   - Organize sections properly

4. **grub.cfg**:
   - Tell GRUB to load kernel.bin

5. **Makefile**:
   - Build everything in correct order

### Phase 2: Future Enhancements (After Hello World works)

- Interrupt handling (IDT setup)
- Keyboard input
- Memory management (paging, heap)
- Process scheduling
- System calls
- File system

---

## Tools We Need

1. **NASM**: Assembles assembly code (`boot.asm` → `boot.o`)
2. **GCC**: Compiles C code (`kernel.c` → `kernel.o`)
3. **LD**: Links object files (`boot.o` + `kernel.o` → `kernel.bin`)
4. **GRUB**: Creates bootable ISO (`kernel.bin` → `zenos.iso`)
5. **QEMU**: Runs the OS (`zenos.iso` → running OS)

---

## Why This Approach?

**Multiboot2 Standard:**
- GRUB handles low-level boot details
- We focus on kernel logic, not bootloader code
- Standardized, well-documented

**VGA Text Mode:**
- Simplest way to output text
- No complex graphics drivers needed
- Direct memory access

**C for Kernel:**
- Readable and maintainable
- Can use functions, structures, etc.
- Compiles to efficient machine code

---

## Ready to Code?

Now that you understand:
- What QEMU provides (virtual hardware)
- How booting works (BIOS → GRUB → Kernel)
- What files we need (boot.asm, kernel.c, linker.ld, grub.cfg, Makefile)
- How the OS works (memory layout, VGA, interrupts)

We can start coding! Each file has a clear purpose, and the flow is:
**Build → ISO → QEMU → Boot → Your Code Runs**

Would you like to start coding now, or do you have questions about any of these concepts?

