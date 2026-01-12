# zenOS

A minimal operating system built from scratch for x86 architecture. This project started as a learning exercise to understand how operating systems work at the lowest level, and has grown into a functional kernel with keyboard input, interrupt handling, and a basic shell.

## What It Does

Right now zenOS can:
- Boot directly in QEMU (no GRUB needed)
- Display text on screen using VGA text mode
- Handle keyboard input through interrupts
- Parse and execute shell commands
- Run a few built-in commands (help, clear, echo, version)

It's pretty basic, but it's a real OS that runs on real (virtual) hardware.

## Building

You'll need a few tools installed:
- NASM (assembler)
- GCC (C compiler)
- LD (linker)
- QEMU (emulator)
- Make (build automation)

On Ubuntu/Debian:
```bash
sudo apt-get install nasm gcc binutils qemu-system-x86 make
```

On Windows with WSL:
```bash
sudo apt-get install nasm gcc binutils qemu-system-x86 make
```

Once you have the tools, building is straightforward:

```bash
make
```

This compiles all the source files and creates `build/kernel.bin`. The build process:
1. Assembles the bootloader (`boot.asm`)
2. Compiles the kernel and drivers (`kernel.c`, `idt.c`, `interrupts.c`, `keyboard.c`, `shell.c`)
3. Links everything into a single kernel binary

## Running

To run zenOS in QEMU:

```bash
make run
```

This launches QEMU with the kernel loaded. You should see:
- Welcome messages
- A shell prompt: `zenOS> `
- Ability to type commands

Make sure to click inside the QEMU window to give it keyboard focus. The OS runs in 32-bit mode using direct kernel boot (no bootloader needed for development).

## Available Commands

- `help` - Show list of available commands
- `clear` - Clear the screen
- `echo <text>` - Print text to screen
- `version` - Show OS version information

## Project Structure

```
zenOS/
├── boot.asm          # Kernel entry point, multiboot header, stack setup
├── kernel.c          # Main kernel code, terminal output, shell integration
├── idt.c / idt.h     # Interrupt Descriptor Table setup
├── interrupts.c      # Interrupt handlers, PIC configuration
├── interrupts.asm    # Low-level interrupt stubs
├── interrupts.h       # Interrupt declarations
├── keyboard.c        # Keyboard driver, scan code conversion
├── keyboard.h        # Keyboard interface
├── shell.c           # Command parser and shell implementation
├── shell.h           # Shell interface
├── linker.ld         # Linker script (memory layout)
└── Makefile          # Build system
```

## How It Works

The boot process is pretty simple:
1. QEMU loads the kernel binary directly (Multiboot v1)
2. Boot code sets up the stack and calls the C kernel
3. Kernel initializes interrupts, keyboard, and shell
4. Shell loop reads commands and executes them

Interrupts are handled through an IDT (Interrupt Descriptor Table). When you press a key, the keyboard controller sends IRQ 1, which gets remapped to interrupt 33. The interrupt handler reads the scan code from port 0x60, converts it to a character, and stores it in a buffer. The shell reads from this buffer to get input.

The shell is basic but functional. It reads lines, parses them into tokens, looks up commands in a table, and executes them. Commands are just function pointers, so adding new ones is straightforward.

## Current Limitations

This is still a work in progress. Some things that don't work yet:
- No timer or clock (can't measure time)
- No memory management (no paging, no heap)
- No processes (single-threaded, no multitasking)
- No file system (can't save or load files)
- Limited keyboard support (no arrow keys, no command history)
- No system calls (everything runs in kernel mode)

Most of these are planned for future versions.

## Future Plans

Short term:
- Add a system timer (PIT) for time tracking and delays
- Implement more shell commands (info, reboot, shutdown)
- Improve terminal features (arrow keys, command history, cursor movement)
- Add basic memory management (paging setup)

Medium term:
- Implement a heap allocator (malloc/free)
- Add process management (multiple processes, context switching)
- Build a simple scheduler (round-robin or priority-based)
- Create a system call interface

Long term:
- Design and implement a basic file system
- Add device drivers for more hardware
- Support for running user programs
- Maybe a simple GUI or more advanced terminal

The goal isn't to build a production OS, but to learn how these systems work. Each feature teaches something new about hardware, software, and the relationship between them.

## Learning Resources

If you're interested in OS development, these resources helped a lot:
- OSDev Wiki (wiki.osdev.org) - Comprehensive OS development resource
- Multiboot Specification - Standard for booting kernels
- Intel x86 Manuals - CPU architecture details
- Various kernel tutorials and hobby OS projects

## License

This is a personal learning project. Feel free to use the code as reference, but it's not production-ready and comes with no guarantees.

## Contributing

This is primarily a learning project, but if you find bugs or have suggestions, feel free to open an issue. Keep in mind this is meant to be educational rather than production code.

