// keyboard.h - keyboard driver interface
// functions for reading keyboard input and managing input buffer

#ifndef KEYBOARD_H
#define KEYBOARD_H

#include <stdint.h>

// type definitions (stdbool.h not available with -ffreestanding)
typedef unsigned char bool;
#define true 1
#define false 0

// keyboard port
#define KEYBOARD_PORT 0x60

// special key codes
#define KEY_ENTER     0x1C
#define KEY_BACKSPACE 0x0E
#define KEY_ESC       0x01
#define KEY_TAB       0x0F
#define KEY_LSHIFT    0x2A
#define KEY_RSHIFT    0x36
#define KEY_CTRL      0x1D
#define KEY_ALT       0x38
#define KEY_CAPSLOCK  0x3A

// buffer size
#define KEYBOARD_BUFFER_SIZE 256

// function declarations
void keyboard_init(void);
void keyboard_process_scan_code(uint8_t scan_code);
char keyboard_read_char(void);
bool keyboard_has_char(void);
void keyboard_clear_buffer(void);

#endif // KEYBOARD_H
