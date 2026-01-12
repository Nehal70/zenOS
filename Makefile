# Makefile - build system for zenOS

# toolchain
AS = nasm
CC = gcc
LD = ld

# compiler flags (32-bit for QEMU direct boot compatibility)
ASFLAGS = -f elf32
CFLAGS = -m32 -ffreestanding -fno-stack-protector -fno-builtin -Wall -Wextra
LDFLAGS = -m elf_i386 -T linker.ld -nostdlib

# directories
BUILD_DIR = build

# files
KERNEL_OBJ = $(BUILD_DIR)/boot.o $(BUILD_DIR)/kernel.o $(BUILD_DIR)/idt.o \
             $(BUILD_DIR)/interrupts.o $(BUILD_DIR)/interrupts_asm.o $(BUILD_DIR)/keyboard.o \
             $(BUILD_DIR)/shell.o
KERNEL_BIN = $(BUILD_DIR)/kernel.bin

.PHONY: all clean run

all: $(KERNEL_BIN)

# create build directory
$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

# assemble bootloader
$(BUILD_DIR)/boot.o: boot.asm | $(BUILD_DIR)
	$(AS) $(ASFLAGS) -o $@ $<

# compile kernel
$(BUILD_DIR)/kernel.o: kernel.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c -o $@ $<

# compile IDT
$(BUILD_DIR)/idt.o: idt.c idt.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c -o $@ $<

# compile interrupts
$(BUILD_DIR)/interrupts.o: interrupts.c interrupts.h idt.h keyboard.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c -o $@ $<

# assemble interrupts
$(BUILD_DIR)/interrupts_asm.o: interrupts.asm | $(BUILD_DIR)
	$(AS) $(ASFLAGS) -o $@ $<

# compile keyboard
$(BUILD_DIR)/keyboard.o: keyboard.c keyboard.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c -o $@ $<

# compile shell
$(BUILD_DIR)/shell.o: shell.c shell.h keyboard.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c -o $@ $<

# link kernel
$(KERNEL_BIN): $(KERNEL_OBJ) linker.ld
	$(LD) $(LDFLAGS) -o $@ $(KERNEL_OBJ)

# run in QEMU (direct kernel boot - no GRUB needed)
run: $(KERNEL_BIN)
	qemu-system-i386 -kernel $(KERNEL_BIN) -m 128M

# clean build artifacts
clean:
	rm -rf $(BUILD_DIR)

