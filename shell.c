// shell.c - simple shell implementation
// phase 1: line input buffer
// phase 2: command parsing
// phase 3: command system
// phase 4: basic commands

#include "shell.h"
#include "keyboard.h"

// type definitions
typedef unsigned int uint32_t;
// bool is already defined in keyboard.h

// forward declarations for terminal functions (from kernel.c)
extern void terminal_putchar(char c);
extern void terminal_writestring(const char* str);

// line buffer for current input
static char line_buffer[SHELL_LINE_BUFFER_SIZE];
static uint32_t line_length = 0;

// command table
static struct command command_table[SHELL_MAX_COMMANDS];
static uint32_t command_count = 0;

// read a complete line from keyboard
// blocks until Enter is pressed, returns the line
char* shell_read_line(void) {
    // reset line buffer
    line_length = 0;
    line_buffer[0] = '\0';
    
    // show prompt
    terminal_writestring(SHELL_PROMPT);
    
    // read characters until Enter
    while (1) {
        // wait for character
        while (!keyboard_has_char()) {
            // busy wait (could use timer interrupt for better approach)
        }
        
        char c = keyboard_read_char();
        
        // handle Enter key
        if (c == '\n') {
            // print newline and return the line
            terminal_putchar('\n');
            line_buffer[line_length] = '\0';  // null terminate
            return line_buffer;
        }
        
        // handle backspace
        if (c == '\b') {
            if (line_length > 0) {
                // remove character from buffer
                line_length--;
                line_buffer[line_length] = '\0';
                
                // erase character on screen (backspace, space, backspace)
                terminal_putchar('\b');
                terminal_putchar(' ');
                terminal_putchar('\b');
            }
            continue;
        }
        
        // handle regular character
        if (line_length < SHELL_LINE_BUFFER_SIZE - 1) {
            // add to buffer
            line_buffer[line_length] = c;
            line_length++;
            line_buffer[line_length] = '\0';
            
            // echo character to screen
            terminal_putchar(c);
        }
        // if buffer full, ignore character (could beep or show error)
    }
}

// parse a line into tokens (command + arguments)
// splits by whitespace, handles multiple spaces/tabs
int shell_parse_line(char* line, char** tokens, int max_tokens) {
    int token_count = 0;
    int i = 0;
    bool in_token = false;
    
    // skip leading whitespace
    while (line[i] == ' ' || line[i] == '\t') {
        i++;
    }
    
    // parse tokens
    while (line[i] != '\0' && token_count < max_tokens) {
        // skip whitespace
        if (line[i] == ' ' || line[i] == '\t') {
            if (in_token) {
                // end of token - null terminate it
                line[i] = '\0';
                in_token = false;
            }
            i++;
            continue;
        }
        
        // start of new token
        if (!in_token) {
            tokens[token_count] = &line[i];
            token_count++;
            in_token = true;
        }
        
        i++;
    }
    
    // null terminate last token if needed
    if (in_token && line[i] == '\0') {
        // already null terminated by end of string
    }
    
    return token_count;
}

// register a command
int shell_register_command(char* name, void (*func)(int, char**), char* description) {
    if (command_count >= SHELL_MAX_COMMANDS) {
        return -1;  // table full
    }
    
    command_table[command_count].name = name;
    command_table[command_count].func = func;
    command_table[command_count].description = description;
    command_count++;
    
    return 0;  // success
}

// execute a command by name
int shell_execute_command(int argc, char** argv) {
    if (argc == 0) {
        return -1;  // no command
    }
    
    // find command in table
    for (uint32_t i = 0; i < command_count; i++) {
        // compare command name (case-sensitive)
        const char* cmd_name = command_table[i].name;
        const char* input_name = argv[0];
        
        // simple string comparison
        int j = 0;
        while (cmd_name[j] != '\0' && input_name[j] != '\0') {
            if (cmd_name[j] != input_name[j]) {
                break;  // not a match
            }
            j++;
        }
        
        // check if both strings ended at same point (match)
        if (cmd_name[j] == '\0' && input_name[j] == '\0') {
            // found command - execute it
            command_table[i].func(argc, argv);
            return 0;  // success
        }
    }
    
    return -1;  // command not found
}

// command implementations

// help command - list all available commands
void cmd_help(int argc, char** argv) {
    terminal_writestring("Available commands:\n");
    
    for (uint32_t i = 0; i < command_count; i++) {
        terminal_writestring("  ");
        terminal_writestring(command_table[i].name);
        
        // align descriptions (simple padding)
        int name_len = 0;
        const char* name = command_table[i].name;
        while (name[name_len] != '\0') name_len++;
        
        // pad to 12 characters
        for (int j = name_len; j < 12; j++) {
            terminal_putchar(' ');
        }
        
        terminal_writestring("- ");
        terminal_writestring(command_table[i].description);
        terminal_putchar('\n');
    }
}

// clear command - clear the screen
void cmd_clear(int argc, char** argv) {
    extern void terminal_clear(void);
    terminal_clear();
}

// echo command - print arguments
void cmd_echo(int argc, char** argv) {
    // skip argv[0] which is the command name
    for (int i = 1; i < argc; i++) {
        terminal_writestring(argv[i]);
        if (i < argc - 1) {
            terminal_putchar(' ');  // space between arguments
        }
    }
    terminal_putchar('\n');
}

// version command - show OS version
void cmd_version(int argc, char** argv) {
    terminal_writestring("zenOS v0.1.0\n");
    terminal_writestring("A minimal operating system\n");
}

// initialize shell and register all commands
void shell_init(void) {
    command_count = 0;
    
    // register all built-in commands
    shell_register_command("help", cmd_help, "show available commands");
    shell_register_command("clear", cmd_clear, "clear the screen");
    shell_register_command("echo", cmd_echo, "echo arguments");
    shell_register_command("version", cmd_version, "show OS version");
}

