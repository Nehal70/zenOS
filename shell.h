// shell.h - simple shell interface
// line input and command parsing

#ifndef SHELL_H
#define SHELL_H

#define SHELL_LINE_BUFFER_SIZE 256
#define SHELL_MAX_TOKENS 32
#define SHELL_MAX_COMMANDS 16
#define SHELL_PROMPT "zenOS> "

// command structure
struct command {
    char* name;                    // command name (e.g., "help")
    void (*func)(int argc, char** argv);  // function to execute
    char* description;              // command description
};

// read a complete line from keyboard (blocks until Enter pressed)
// returns pointer to line buffer (null-terminated)
// line buffer is reused on each call
char* shell_read_line(void);

// parse a line into tokens (command + arguments)
// line: input line to parse
// tokens: array to store token pointers (must be at least SHELL_MAX_TOKENS)
// max_tokens: maximum number of tokens (usually SHELL_MAX_TOKENS)
// returns: number of tokens parsed (0 if empty line)
int shell_parse_line(char* line, char** tokens, int max_tokens);

// register a command
// name: command name (e.g., "help")
// func: function to call when command is executed
// description: description shown in help
// returns: 0 on success, -1 if table is full
int shell_register_command(char* name, void (*func)(int, char**), char* description);

// execute a command by name
// argc: number of arguments (including command name)
// argv: array of argument strings (argv[0] is command name)
// returns: 0 if command found and executed, -1 if command not found
int shell_execute_command(int argc, char** argv);

// initialize shell (register built-in commands)
void shell_init(void);

#endif // SHELL_H

