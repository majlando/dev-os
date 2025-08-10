// =============================================================================
// dev-os Enhanced Shell: Header file
// =============================================================================

#ifndef SHELL_H
#define SHELL_H

#include "kernel.h"

// Constants
#define MAX_COMMAND_LENGTH 256
#define HISTORY_SIZE 50
#define MAX_ARGS 32
#define MAX_ENV_VARS 32
#define MAX_ENV_LENGTH 256
#define MAX_JOBS 16

// Return codes
#define SHELL_CONTINUE 0
#define SHELL_EXIT 1
#define SHELL_ERROR -1

// Process structure for job control
typedef struct {
    int pid;
    char command[MAX_COMMAND_LENGTH];
    bool running;
} process_t;

// Shell functions
void shell_initialize(void);
void shell_run(void);
void display_prompt(void);
bool read_command_line(char* buffer, int max_length);
int execute_command_line(const char* command_line);
int execute_simple_command(const char* command_line);

// Pipeline and redirection
int execute_pipeline(const char* command_line);
int execute_with_redirection(const char* command_line);
int execute_background(const char* command_line);

// Built-in commands
int cmd_help(void);
int cmd_cd(const char* path);
int cmd_pwd(void);
int cmd_export(const char* env_string);
int cmd_history(void);
int cmd_jobs(void);
int cmd_ps(void);

// File operations
int cmd_ls(int argc, char** args);
int cmd_cat(int argc, char** args);
int cmd_echo(int argc, char** args);
int cmd_cp(int argc, char** args);
int cmd_mv(int argc, char** args);
int cmd_rm(int argc, char** args);
int cmd_mkdir(int argc, char** args);
int cmd_rmdir(int argc, char** args);

// Text editor
int cmd_nano(int argc, char** args);

// Network utilities
int cmd_ping(int argc, char** args);
int cmd_ifconfig(void);

// GUI system
int cmd_gui(void);

// Tab completion and history
bool tab_complete(char* buffer, int* pos, int max_length);
void add_to_history(const char* command);

// Environment variables
void shell_set_env(const char* name, const char* value);
const char* shell_get_env(const char* name);

// Utility functions
void clear_current_line(void);
int parse_command_line(const char* command_line, char** args);

#endif // SHELL_H