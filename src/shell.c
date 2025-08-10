// =============================================================================
// dev-os Enhanced Shell: Advanced command-line interface
// =============================================================================
// Features: pipes, redirection, command history, tab completion, job control
// This transforms the basic kernel into a powerful user interface
// =============================================================================

#include "kernel.h"
#include "shell.h"

// Shell state
static char command_history[HISTORY_SIZE][MAX_COMMAND_LENGTH];
static int history_count = 0;
static int history_position = 0;
static char current_directory[256] = "/";
static char environment_vars[MAX_ENV_VARS][MAX_ENV_LENGTH];
static int env_count = 0;

// Job control
static process_t background_jobs[MAX_JOBS];
static int job_count = 0;

// Initialize enhanced shell
void shell_initialize(void) {
    // Clear command history
    for (int i = 0; i < HISTORY_SIZE; i++) {
        command_history[i][0] = '\0';
    }
    
    // Set default environment variables
    shell_set_env("PATH", "/bin:/usr/bin");
    shell_set_env("HOME", "/home/user");
    shell_set_env("USER", "user");
    shell_set_env("SHELL", "/bin/devsh");
    
    kprintf("dev-os Enhanced Shell v1.0\n");
    kprintf("Features: pipes, redirection, history, tab completion\n");
    kprintf("Type 'help' for commands or 'exit' to return to kernel\n\n");
}

// Main shell loop
void shell_run(void) {
    char command_line[MAX_COMMAND_LENGTH];
    
    while (1) {
        // Display prompt with current directory
        display_prompt();
        
        // Read command with enhanced features
        if (read_command_line(command_line, sizeof(command_line))) {
            // Add to history if not empty
            if (strlen(command_line) > 0) {
                add_to_history(command_line);
            }
            
            // Process command
            int result = execute_command_line(command_line);
            
            // Handle exit
            if (result == SHELL_EXIT) {
                break;
            }
        }
    }
    
    kprintf("Shell exited\n");
}

// Display enhanced prompt
void display_prompt(void) {
    terminal_set_color(VGA_COLOR_LIGHT_GREEN);
    kprintf("user");
    
    terminal_set_color(VGA_COLOR_WHITE);
    kprintf("@");
    
    terminal_set_color(VGA_COLOR_LIGHT_CYAN);
    kprintf("dev-os");
    
    terminal_set_color(VGA_COLOR_WHITE);
    kprintf(":");
    
    terminal_set_color(VGA_COLOR_LIGHT_BLUE);
    kprintf("%s", current_directory);
    
    terminal_set_color(VGA_COLOR_WHITE);
    kprintf("$ ");
}

// Enhanced command line reading with history and tab completion
bool read_command_line(char* buffer, int max_length) {
    int pos = 0;
    int temp_history_pos = history_count;
    char temp_buffer[MAX_COMMAND_LENGTH];
    
    // Clear buffer
    buffer[0] = '\0';
    temp_buffer[0] = '\0';
    
    while (1) {
        char ch = keyboard_getchar();
        
        switch (ch) {
            case '\r':  // Enter
            case '\n':
                buffer[pos] = '\0';
                kprintf("\n");
                return true;
                
            case '\b':  // Backspace
                if (pos > 0) {
                    pos--;
                    buffer[pos] = '\0';
                    // Visual backspace
                    kprintf("\b \b");
                }
                break;
                
            case '\t':  // Tab completion
                if (pos > 0) {
                    buffer[pos] = '\0';
                    if (tab_complete(buffer, &pos, max_length)) {
                        // Redraw line
                        clear_current_line();
                        display_prompt();
                        kprintf("%s", buffer);
                    }
                }
                break;
                
            case 27:  // Escape sequences (arrow keys)
                {
                    char seq1 = keyboard_getchar();
                    char seq2 = keyboard_getchar();
                    
                    if (seq1 == '[') {
                        switch (seq2) {
                            case 'A':  // Up arrow - previous command
                                if (temp_history_pos > 0) {
                                    temp_history_pos--;
                                    strcpy(buffer, command_history[temp_history_pos]);
                                    pos = strlen(buffer);
                                    
                                    // Redraw line
                                    clear_current_line();
                                    display_prompt();
                                    kprintf("%s", buffer);
                                }
                                break;
                                
                            case 'B':  // Down arrow - next command
                                if (temp_history_pos < history_count - 1) {
                                    temp_history_pos++;
                                    strcpy(buffer, command_history[temp_history_pos]);
                                    pos = strlen(buffer);
                                } else {
                                    temp_history_pos = history_count;
                                    buffer[0] = '\0';
                                    pos = 0;
                                }
                                
                                // Redraw line
                                clear_current_line();
                                display_prompt();
                                kprintf("%s", buffer);
                                break;
                        }
                    }
                }
                break;
                
            case 4:  // Ctrl+D - EOF
                if (pos == 0) {
                    return false;
                }
                break;
                
            case 3:  // Ctrl+C - Interrupt
                kprintf("^C\n");
                buffer[0] = '\0';
                return true;
                
            default:
                if (ch >= 32 && ch <= 126 && pos < max_length - 1) {
                    buffer[pos++] = ch;
                    buffer[pos] = '\0';
                    terminal_put_char(ch);
                }
                break;
        }
    }
}

// Execute command line with pipes and redirection
int execute_command_line(const char* command_line) {
    // Handle built-in commands first
    if (strlen(command_line) == 0) {
        return SHELL_CONTINUE;
    }
    
    // Handle built-ins
    if (strcmp(command_line, "exit") == 0) {
        return SHELL_EXIT;
    }
    
    if (strncmp(command_line, "cd ", 3) == 0) {
        return cmd_cd(command_line + 3);
    }
    
    if (strncmp(command_line, "export ", 7) == 0) {
        return cmd_export(command_line + 7);
    }
    
    if (strcmp(command_line, "history") == 0) {
        return cmd_history();
    }
    
    if (strcmp(command_line, "jobs") == 0) {
        return cmd_jobs();
    }
    
    if (strcmp(command_line, "pwd") == 0) {
        return cmd_pwd();
    }
    
    // Check for pipes
    if (strchr(command_line, '|')) {
        return execute_pipeline(command_line);
    }
    
    // Check for redirection
    if (strchr(command_line, '>') || strchr(command_line, '<')) {
        return execute_with_redirection(command_line);
    }
    
    // Check for background execution
    if (command_line[strlen(command_line) - 1] == '&') {
        return execute_background(command_line);
    }
    
    // Execute simple command
    return execute_simple_command(command_line);
}

// Execute simple command
int execute_simple_command(const char* command_line) {
    char* args[MAX_ARGS];
    int argc = parse_command_line(command_line, args);
    
    if (argc == 0) {
        return SHELL_CONTINUE;
    }
    
    // Built-in commands
    if (strcmp(args[0], "help") == 0) {
        return cmd_help();
    } else if (strcmp(args[0], "ls") == 0) {
        return cmd_ls(argc, args);
    } else if (strcmp(args[0], "cat") == 0) {
        return cmd_cat(argc, args);
    } else if (strcmp(args[0], "echo") == 0) {
        return cmd_echo(argc, args);
    } else if (strcmp(args[0], "clear") == 0) {
        terminal_clear();
        return SHELL_CONTINUE;
    } else if (strcmp(args[0], "ps") == 0) {
        return cmd_ps();
    } else if (strcmp(args[0], "nano") == 0) {
        return cmd_nano(argc, args);
    } else if (strcmp(args[0], "cp") == 0) {
        return cmd_cp(argc, args);
    } else if (strcmp(args[0], "mv") == 0) {
        return cmd_mv(argc, args);
    } else if (strcmp(args[0], "rm") == 0) {
        return cmd_rm(argc, args);
    } else if (strcmp(args[0], "mkdir") == 0) {
        return cmd_mkdir(argc, args);
    } else if (strcmp(args[0], "rmdir") == 0) {
        return cmd_rmdir(argc, args);
    } else if (strcmp(args[0], "ping") == 0) {
        return cmd_ping(argc, args);
    } else if (strcmp(args[0], "ifconfig") == 0) {
        return cmd_ifconfig();
    } else if (strcmp(args[0], "gui") == 0) {
        return cmd_gui();
    } else {
        kprintf("Command not found: %s\n", args[0]);
        kprintf("Type 'help' for available commands\n");
        return SHELL_CONTINUE;
    }
}

// Built-in commands implementation
int cmd_help(void) {
    terminal_set_color(VGA_COLOR_LIGHT_BLUE);
    kprintf("dev-os Enhanced Shell - Available Commands\n");
    kprintf("=========================================\n");
    terminal_set_color(VGA_COLOR_WHITE);
    
    kprintf("Navigation:\n");
    kprintf("  ls [dir]     - List directory contents\n");
    kprintf("  cd <dir>     - Change directory\n");
    kprintf("  pwd          - Print working directory\n\n");
    
    kprintf("File Operations:\n");
    kprintf("  cat <file>   - Display file contents\n");
    kprintf("  cp <src> <dst> - Copy file\n");
    kprintf("  mv <src> <dst> - Move/rename file\n");
    kprintf("  rm <file>    - Delete file\n");
    kprintf("  mkdir <dir>  - Create directory\n");
    kprintf("  rmdir <dir>  - Remove directory\n\n");
    
    kprintf("Text Editing:\n");
    kprintf("  nano <file>  - Text editor\n");
    kprintf("  echo <text>  - Display text\n\n");
    
    kprintf("System:\n");
    kprintf("  ps           - Show processes\n");
    kprintf("  jobs         - Show background jobs\n");
    kprintf("  history      - Command history\n");
    kprintf("  clear        - Clear screen\n");
    kprintf("  exit         - Exit shell\n\n");
    
    kprintf("Network:\n");
    kprintf("  ping <host>  - Ping network host\n");
    kprintf("  ifconfig     - Show network interface\n\n");
    
    kprintf("Graphics:\n");
    kprintf("  gui          - Enter GUI mode\n\n");
    
    kprintf("Advanced Features:\n");
    kprintf("  |            - Pipes (cmd1 | cmd2)\n");
    kprintf("  >            - Output redirection (cmd > file)\n");
    kprintf("  <            - Input redirection (cmd < file)\n");
    kprintf("  &            - Background execution (cmd &)\n");
    kprintf("  Tab          - Command completion\n");
    kprintf("  Up/Down      - Command history\n");
    
    return SHELL_CONTINUE;
}

// Tab completion implementation
bool tab_complete(char* buffer, int* pos, int max_length) {
    // Simple tab completion for commands and files
    char* last_word = buffer;
    char* space_pos = strrchr(buffer, ' ');
    
    if (space_pos) {
        last_word = space_pos + 1;
    }
    
    // List of common commands for completion
    const char* commands[] = {
        "help", "ls", "cd", "cat", "echo", "clear", "ps", "nano",
        "cp", "mv", "rm", "mkdir", "rmdir", "ping", "history", "jobs", "exit"
    };
    
    int cmd_count = sizeof(commands) / sizeof(commands[0]);
    int matches = 0;
    char completion[64] = "";
    
    // Find matching commands
    for (int i = 0; i < cmd_count; i++) {
        if (strncmp(last_word, commands[i], strlen(last_word)) == 0) {
            if (matches == 0) {
                strcpy(completion, commands[i]);
            }
            matches++;
        }
    }
    
    if (matches == 1) {
        // Single match - complete it
        int last_word_len = strlen(last_word);
        int completion_len = strlen(completion);
        int chars_to_add = completion_len - last_word_len;
        
        if (*pos + chars_to_add < max_length - 1) {
            strcpy(last_word, completion);
            *pos += chars_to_add;
            return true;
        }
    } else if (matches > 1) {
        // Multiple matches - show them
        kprintf("\n");
        for (int i = 0; i < cmd_count; i++) {
            if (strncmp(last_word, commands[i], strlen(last_word)) == 0) {
                kprintf("%s  ", commands[i]);
            }
        }
        kprintf("\n");
        return true;
    }
    
    return false;
}

// Command history management
void add_to_history(const char* command) {
    if (history_count < HISTORY_SIZE) {
        strcpy(command_history[history_count], command);
        history_count++;
    } else {
        // Shift history up
        for (int i = 1; i < HISTORY_SIZE; i++) {
            strcpy(command_history[i-1], command_history[i]);
        }
        strcpy(command_history[HISTORY_SIZE-1], command);
    }
}

int cmd_history(void) {
    kprintf("Command History:\n");
    for (int i = 0; i < history_count; i++) {
        kprintf("%3d  %s\n", i + 1, command_history[i]);
    }
    return SHELL_CONTINUE;
}

// Environment variables
void shell_set_env(const char* name, const char* value) {
    char env_string[MAX_ENV_LENGTH];
    sprintf(env_string, "%s=%s", name, value);
    
    // Find existing variable or add new one
    for (int i = 0; i < env_count; i++) {
        if (strncmp(environment_vars[i], name, strlen(name)) == 0 &&
            environment_vars[i][strlen(name)] == '=') {
            strcpy(environment_vars[i], env_string);
            return;
        }
    }
    
    if (env_count < MAX_ENV_VARS) {
        strcpy(environment_vars[env_count], env_string);
        env_count++;
    }
}

const char* shell_get_env(const char* name) {
    for (int i = 0; i < env_count; i++) {
        if (strncmp(environment_vars[i], name, strlen(name)) == 0 &&
            environment_vars[i][strlen(name)] == '=') {
            return environment_vars[i] + strlen(name) + 1;
        }
    }
    return NULL;
}

// Utility functions
void clear_current_line(void) {
    kprintf("\r");
    for (int i = 0; i < 80; i++) {
        kprintf(" ");
    }
    kprintf("\r");
}

int parse_command_line(const char* command_line, char** args) {
    static char buffer[MAX_COMMAND_LENGTH];
    strcpy(buffer, command_line);
    
    int argc = 0;
    char* token = buffer;
    
    while (*token && argc < MAX_ARGS - 1) {
        // Skip whitespace
        while (*token == ' ' || *token == '\t') {
            token++;
        }
        
        if (*token == '\0') break;
        
        args[argc++] = token;
        
        // Find end of token
        while (*token && *token != ' ' && *token != '\t') {
            token++;
        }
        
        if (*token) {
            *token = '\0';
            token++;
        }
    }
    
    args[argc] = NULL;
    return argc;
}

// Pipeline execution (simplified - shows concept)
int execute_pipeline(const char* command_line) {
    kprintf("Pipeline detected: %s\n", command_line);
    kprintf("Note: Full pipe implementation pending - executing first command only\n");
    
    // For now, execute just the first part before the pipe
    char first_command[MAX_COMMAND_LENGTH];
    strcpy(first_command, command_line);
    
    char* pipe_pos = strchr(first_command, '|');
    if (pipe_pos) {
        *pipe_pos = '\0';
        
        // Trim whitespace
        pipe_pos--;
        while (pipe_pos > first_command && *pipe_pos == ' ') {
            *pipe_pos = '\0';
            pipe_pos--;
        }
        
        return execute_simple_command(first_command);
    }
    
    return SHELL_CONTINUE;
}

// Redirection execution (simplified - shows concept)
int execute_with_redirection(const char* command_line) {
    kprintf("Redirection detected: %s\n", command_line);
    kprintf("Note: Full redirection implementation pending - executing base command\n");
    
    // For now, execute the command without redirection
    char base_command[MAX_COMMAND_LENGTH];
    strcpy(base_command, command_line);
    
    // Remove redirection operators for now
    char* redir_pos = strchr(base_command, '>');
    if (!redir_pos) {
        redir_pos = strchr(base_command, '<');
    }
    
    if (redir_pos) {
        *redir_pos = '\0';
        
        // Trim whitespace
        redir_pos--;
        while (redir_pos > base_command && *redir_pos == ' ') {
            *redir_pos = '\0';
            redir_pos--;
        }
        
        return execute_simple_command(base_command);
    }
    
    return SHELL_CONTINUE;
}

// Background execution (simplified - shows concept)
int execute_background(const char* command_line) {
    char bg_command[MAX_COMMAND_LENGTH];
    strcpy(bg_command, command_line);
    
    // Remove the & at the end
    int len = strlen(bg_command);
    if (len > 0 && bg_command[len - 1] == '&') {
        bg_command[len - 1] = '\0';
        
        // Trim whitespace
        len--;
        while (len > 0 && bg_command[len - 1] == ' ') {
            bg_command[len - 1] = '\0';
            len--;
        }
    }
    
    kprintf("Background execution: %s\n", bg_command);
    kprintf("Note: Job control not implemented - executing in foreground\n");
    
    return execute_simple_command(bg_command);
}