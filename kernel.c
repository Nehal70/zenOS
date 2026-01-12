// kernel.c - main kernel code
// handles terminal output and kernel initialization

// type definitions (must come first)
typedef unsigned char uint8_t;
typedef unsigned short uint16_t;
typedef unsigned int size_t;
typedef unsigned char bool;
#define true 1
#define false 0

// forward declarations for external functions
void interrupts_init(void);
void keyboard_init(void);
bool keyboard_has_char(void);
char keyboard_read_char(void);

// shell functions
void shell_init(void);
char* shell_read_line(void);
int shell_parse_line(char* line, char** tokens, int max_tokens);
int shell_execute_command(int argc, char** argv);

// VGA text mode constants
#define VGA_WIDTH 80
#define VGA_HEIGHT 25
#define VGA_MEMORY 0xB8000

// color constants
#define COLOR_BLACK 0
#define COLOR_BLUE 1
#define COLOR_GREEN 2
#define COLOR_CYAN 3
#define COLOR_RED 4
#define COLOR_MAGENTA 5
#define COLOR_BROWN 6
#define COLOR_LIGHT_GRAY 7
#define COLOR_DARK_GRAY 8
#define COLOR_LIGHT_BLUE 9
#define COLOR_LIGHT_GREEN 10
#define COLOR_LIGHT_CYAN 11
#define COLOR_LIGHT_RED 12
#define COLOR_LIGHT_MAGENTA 13
#define COLOR_YELLOW 14
#define COLOR_WHITE 15

// combine foreground and background into color byte
#define VGA_COLOR(fg, bg) ((bg << 4) | fg)

// terminal state
static size_t terminal_row = 0;
static size_t terminal_column = 0;
static uint8_t terminal_color = VGA_COLOR(COLOR_LIGHT_GRAY, COLOR_BLACK);

// create VGA entry (character + color)
static inline uint16_t vga_entry(unsigned char uc, uint8_t color) {
    return (uint16_t) uc | (uint16_t) color << 8;
}

// clear the entire screen
void terminal_clear(void) {
    uint16_t* vga = (uint16_t*) VGA_MEMORY;
    for (size_t y = 0; y < VGA_HEIGHT; y++) {
        for (size_t x = 0; x < VGA_WIDTH; x++) {
            const size_t index = y * VGA_WIDTH + x;
            vga[index] = vga_entry(' ', terminal_color);
        }
    }
    terminal_row = 0;
    terminal_column = 0;
}

// write a single character at current position
void terminal_putchar(char c) {
    if (c == '\n') {
        terminal_column = 0;
        if (++terminal_row == VGA_HEIGHT) {
            terminal_row = 0;
        }
        return;
    }
    
    uint16_t* vga = (uint16_t*) VGA_MEMORY;
    const size_t index = terminal_row * VGA_WIDTH + terminal_column;
    vga[index] = vga_entry(c, terminal_color);
    
    if (++terminal_column == VGA_WIDTH) {
        terminal_column = 0;
        if (++terminal_row == VGA_HEIGHT) {
            terminal_row = 0;
        }
    }
}

// write a string of specified length
void terminal_write(const char* data, size_t size) {
    for (size_t i = 0; i < size; i++) {
        terminal_putchar(data[i]);
    }
}

// write a null-terminated string
void terminal_writestring(const char* data) {
    while (*data) {
        terminal_putchar(*data++);
    }
}

// main kernel entry point (called from boot.asm)
void kernel_main(void) {
    // initialize terminal - clear screen and reset cursor
    terminal_clear();
    
    // print welcome messages
    terminal_writestring("Hello, World from zenOS!\n");
    terminal_writestring("Welcome to your custom operating system.\n");
    terminal_writestring("Simple shell is now available!\n");
    terminal_writestring("Type 'help' to see available commands.\n\n");
    
    // initialize interrupts and keyboard
    interrupts_init();
    keyboard_init();
    
    // initialize shell (registers commands)
    shell_init();
    
    // token buffer for parsing
    char* tokens[32];  // SHELL_MAX_TOKENS
    
    // main shell loop
    while (1) {
        // read a line from keyboard
        char* line = shell_read_line();
        
        // skip empty lines
        if (line[0] == '\0') {
            continue;
        }
        
        // parse line into tokens
        int argc = shell_parse_line(line, tokens, 32);
        
        if (argc == 0) {
            continue;  // empty line
        }
        
        // execute command
        int result = shell_execute_command(argc, tokens);
        
        // handle unknown command
        if (result != 0) {
            terminal_writestring("Unknown command: ");
            terminal_writestring(tokens[0]);
            terminal_writestring("\nType 'help' for available commands.\n");
        }
    }
}


