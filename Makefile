# Makefile - build system for zenOS

# toolchain
AS = nasm
CC = gcc
LD = ld

# compiler flags
ASFLAGS = -f elf64
CFLAGS = -m64 -ffreestanding -fno-stack-protector -fno-builtin -Wall -Wextra
LDFLAGS = -m elf_x86_64 -T linker.ld -nostdlib

# directories
BUILD_DIR = build

# files
KERNEL_OBJ = $(BUILD_DIR)/boot.o $(BUILD_DIR)/kernel.o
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

# link kernel
$(KERNEL_BIN): $(KERNEL_OBJ) linker.ld
	$(LD) $(LDFLAGS) -o $@ $(KERNEL_OBJ)

# run in QEMU (direct kernel boot - no GRUB needed)
run: $(KERNEL_BIN)
	qemu-system-x86_64 -kernel $(KERNEL_BIN) -m 128M

# clean build artifacts
clean:
	rm -rf $(BUILD_DIR)

