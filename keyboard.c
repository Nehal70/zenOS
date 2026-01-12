// keyboard.c - keyboard driver implementation
// reads scan codes from keyboard port, converts to characters, manages input buffer

#include "keyboard.h"
#include <stddef.h>

// input buffer (circular buffer)
static char keyboard_buffer[KEYBOARD_BUFFER_SIZE];
static uint32_t buffer_read_pos = 0;
static uint32_t buffer_write_pos = 0;
static uint32_t buffer_count = 0;

// shift state
static bool shift_pressed = false;
static bool caps_lock = false;

// scan code to character conversion table (US QWERTY layout)
// index = scan code, value = character (lowercase)
static const char scan_code_to_char[128] = {
    0,   0,   '1', '2', '3', '4', '5', '6',  // 0x00-0x07
    '7', '8', '9', '0', '-', '=', 0,   0,    // 0x08-0x0F
    'q', 'w', 'e', 'r', 't', 'y', 'u', 'i',  // 0x10-0x17
    'o', 'p', '[', ']', '\n', 0,   'a', 's', // 0x18-0x1F
    'd', 'f', 'g', 'h', 'j', 'k', 'l', ';',  // 0x20-0x27
    '\'', '`', 0,   '\\', 'z', 'x', 'c', 'v', // 0x28-0x2F
    'b', 'n', 'm', ',', '.', '/', 0,   0,    // 0x30-0x37
    0,   ' ', 0,   0,   0,   0,   0,   0,    // 0x38-0x3F
    0,   0,   0,   0,   0,   0,   0,   0,    // 0x40-0x47
    0,   0,   0,   0,   0,   0,   0,   0,    // 0x48-0x4F
    0,   0,   0,   0,   0,   0,   0,   0,    // 0x50-0x57
    0,   0,   0,   0,   0,   0,   0,   0,    // 0x58-0x5F
    0,   0,   0,   0,   0,   0,   0,   0,    // 0x60-0x67
    0,   0,   0,   0,   0,   0,   0,   0,    // 0x68-0x6F
    0,   0,   0,   0,   0,   0,   0,   0,    // 0x70-0x77
    0,   0,   0,   0,   0,   0,   0,   0     // 0x78-0x7F
};

// scan code to character conversion table (shifted/uppercase)
static const char scan_code_to_char_shift[128] = {
    0,   0,   '!', '@', '#', '$', '%', '^',  // 0x00-0x07
    '&', '*', '(', ')', '_', '+', 0,   0,    // 0x08-0x0F
    'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I',  // 0x10-0x17
    'O', 'P', '{', '}', '\n', 0,   'A', 'S', // 0x18-0x1F
    'D', 'F', 'G', 'H', 'J', 'K', 'L', ':',  // 0x20-0x27
    '"', '~', 0,   '|', 'Z', 'X', 'C', 'V', // 0x28-0x2F
    'B', 'N', 'M', '<', '>', '?', 0,   0,    // 0x30-0x37
    0,   ' ', 0,   0,   0,   0,   0,   0,    // 0x38-0x3F
    0,   0,   0,   0,   0,   0,   0,   0,    // 0x40-0x47
    0,   0,   0,   0,   0,   0,   0,   0,    // 0x48-0x4F
    0,   0,   0,   0,   0,   0,   0,   0,    // 0x50-0x57
    0,   0,   0,   0,   0,   0,   0,   0,    // 0x60-0x67
    0,   0,   0,   0,   0,   0,   0,   0,    // 0x68-0x6F
    0,   0,   0,   0,   0,   0,   0,   0,    // 0x70-0x77
    0,   0,   0,   0,   0,   0,   0,   0     // 0x78-0x7F
};

// add character to buffer
static void buffer_add(char c) {
    if (buffer_count < KEYBOARD_BUFFER_SIZE) {
        keyboard_buffer[buffer_write_pos] = c;
        buffer_write_pos = (buffer_write_pos + 1) % KEYBOARD_BUFFER_SIZE;
        buffer_count++;
    }
    // if buffer is full, character is dropped (could add error handling)
}

// read character from buffer
static char buffer_read(void) {
    if (buffer_count > 0) {
        char c = keyboard_buffer[buffer_read_pos];
        buffer_read_pos = (buffer_read_pos + 1) % KEYBOARD_BUFFER_SIZE;
        buffer_count--;
        return c;
    }
    return 0;  // buffer empty
}

// initialize keyboard driver
void keyboard_init(void) {
    keyboard_clear_buffer();
    shift_pressed = false;
    caps_lock = false;
}

// clear keyboard buffer
void keyboard_clear_buffer(void) {
    buffer_read_pos = 0;
    buffer_write_pos = 0;
    buffer_count = 0;
}

// check if buffer has characters
bool keyboard_has_char(void) {
    return buffer_count > 0;
}

// read character from buffer (returns 0 if buffer empty)
char keyboard_read_char(void) {
    return buffer_read();
}

// process scan code from keyboard
void keyboard_process_scan_code(uint8_t scan_code) {
    // check if this is a key release (scan code > 0x80)
    bool key_released = (scan_code & 0x80) != 0;
    
    if (key_released) {
        // key was released - handle modifier keys
        uint8_t key_code = scan_code & 0x7F;
        
        if (key_code == KEY_LSHIFT || key_code == KEY_RSHIFT) {
            shift_pressed = false;
        }
        // ignore other key releases for now
        return;
    }
    
    // key was pressed - handle it
    switch (scan_code) {
        case KEY_LSHIFT:
        case KEY_RSHIFT:
            shift_pressed = true;
            break;
            
        case KEY_CAPSLOCK:
            caps_lock = !caps_lock;
            break;
            
        case KEY_BACKSPACE:
            // send backspace character (we'll handle it in terminal)
            buffer_add('\b');
            break;
            
        case KEY_ENTER:
            buffer_add('\n');
            break;
            
        case KEY_TAB:
            buffer_add('\t');
            break;
            
        default:
            // regular character key
            if (scan_code < 128) {
                char c;
                
                // determine if we should use uppercase
                bool use_uppercase = shift_pressed ^ caps_lock;
                
                if (use_uppercase) {
                    c = scan_code_to_char_shift[scan_code];
                } else {
                    c = scan_code_to_char[scan_code];
                }
                
                // if character is valid, add to buffer
                if (c != 0) {
                    buffer_add(c);
                }
            }
            break;
    }
}
