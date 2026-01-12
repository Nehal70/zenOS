/* linker.ld - tells linker how to arrange code in memory */

ENTRY(_start)

SECTIONS
{
    /* kernel starts at 1MB (standard location, avoids BIOS memory) */
    . = 1M;

    /* multiboot header must be in first 8KB */
    .multiboot : {
        *(.multiboot_header)
    }

    /* code section */
    .text : ALIGN(4K) {
        *(.text)
    }

    /* read-only data */
    .rodata : ALIGN(4K) {
        *(.rodata)
    }

    /* initialized data */
    .data : ALIGN(4K) {
        *(.data)
    }

    /* uninitialized data and stack */
    .bss : ALIGN(4K) {
        *(COMMON)
        *(.bss)
    }
}


