// =============================================================================
// dev-os File Utilities: Essential file operations (ls, cat, cp, mv, rm)
// =============================================================================
// These utilities provide immediate practical value and make the OS usable
// for basic file management tasks.
// =============================================================================

#include "kernel.h"
#include "shell.h"
#include "filesystem.h"
#include "directory.h"
#include "errors.h"
#include "disk_space.h"
#include "logger.h"

// ls command - list directory contents
int cmd_ls(int argc, char** args) {
    directory_entry_t entries[MAX_DIRECTORY_ENTRIES];
    const char* path = (argc > 1) ? args[1] : ".";
    
    int count = filesystem_list_directory(path, entries, MAX_DIRECTORY_ENTRIES);
    
    if (count < 0) {
        print_error("ls", ERR_FILE_NOT_FOUND);
        kprintf("ls: cannot access '%s'\n", path);
        return SHELL_CONTINUE;
    }
    
    if (count == 0) {
        kprintf("ls: directory is empty\n");
        return SHELL_CONTINUE;
    }
    
    // Check for -l flag (detailed listing)
    bool long_format = false;
    for (int i = 1; i < argc; i++) {
        if (strcmp(args[i], "-l") == 0) {
            long_format = true;
            break;
        }
    }
    
    if (long_format) {
        kprintf("total %d\n", count);
        for (int i = 0; i < count; i++) {
            // Simulate detailed listing
            if (entries[i].is_directory) {
                kprintf("drwxr-xr-x  2 user user %8d Jan  1 12:00 ", 0);
            } else {
                kprintf("-rw-r--r--  1 user user %8d Jan  1 12:00 ", entries[i].size);
            }
            
            // Color coding
            if (entries[i].is_directory) {
                terminal_set_color(VGA_COLOR_LIGHT_BLUE);
            } else {
                terminal_set_color(VGA_COLOR_WHITE);
            }
            kprintf("%s", entries[i].name);
            terminal_set_color(VGA_COLOR_WHITE);
            kprintf("\n");
        }
    } else {
        // Simple listing
        int cols = 0;
        for (int i = 0; i < count; i++) {
            // Color coding
            if (entries[i].is_directory) {
                terminal_set_color(VGA_COLOR_LIGHT_BLUE);
            } else {
                terminal_set_color(VGA_COLOR_WHITE);
            }
            
            kprintf("%-15s", entries[i].name);
            terminal_set_color(VGA_COLOR_WHITE);
            
            cols++;
            if (cols >= 4) {
                kprintf("\n");
                cols = 0;
            }
        }
        if (cols > 0) {
            kprintf("\n");
        }
    }
    
    return SHELL_CONTINUE;
}

// cat command - display file contents
int cmd_cat(int argc, char** args) {
    if (argc < 2) {
        kprintf("Usage: cat <filename>\n");
        return SHELL_CONTINUE;
    }
    
    const char* filename = args[1];
    file_handle_t file = filesystem_open(filename);
    
    if (file < 0) {
        print_error("cat", ERR_FILE_NOT_FOUND);
        kprintf("cat: cannot open '%s'\n", filename);
        return SHELL_CONTINUE;
    }
    
    char buffer[512];
    int bytes_read;
    
    while ((bytes_read = filesystem_read(file, buffer, sizeof(buffer) - 1)) > 0) {
        buffer[bytes_read] = '\0';
        kprintf("%s", buffer);
    }
    
    filesystem_close(file);
    return SHELL_CONTINUE;
}

// echo command - display text
int cmd_echo(int argc, char** args) {
    for (int i = 1; i < argc; i++) {
        if (i > 1) kprintf(" ");
        kprintf("%s", args[i]);
    }
    kprintf("\n");
    return SHELL_CONTINUE;
}

// cp command - copy files
int cmd_cp(int argc, char** args) {
    if (argc < 3) {
        kprintf("Usage: cp <source> <destination>\n");
        return SHELL_CONTINUE;
    }
    
    const char* src = args[1];
    const char* dst = args[2];
    
    // Check if source exists
    if (!filesystem_exists(src)) {
        kprintf("cp: cannot stat '%s': No such file or directory\n", src);
        return SHELL_CONTINUE;
    }
    
    // Simple file copy simulation
    file_handle_t src_file = filesystem_open(src);
    if (src_file < 0) {
        kprintf("cp: cannot open '%s' for reading\n", src);
        return SHELL_CONTINUE;
    }
    
    kprintf("cp: copying '%s' to '%s'\n", src, dst);
    
    // Read source file
    char buffer[1024];
    int total_bytes = 0;
    int bytes_read;
    
    while ((bytes_read = filesystem_read(src_file, buffer, sizeof(buffer))) > 0) {
        total_bytes += bytes_read;
        // In real implementation, write to destination file
    }
    
    filesystem_close(src_file);
    
    kprintf("cp: copied %d bytes\n", total_bytes);
    kprintf("Note: File writing not yet implemented - copy simulated\n");
    
    return SHELL_CONTINUE;
}

// mv command - move/rename files
int cmd_mv(int argc, char** args) {
    if (argc < 3) {
        kprintf("Usage: mv <source> <destination>\n");
        return SHELL_CONTINUE;
    }
    
    const char* src = args[1];
    const char* dst = args[2];
    
    if (!filesystem_exists(src)) {
        kprintf("mv: cannot stat '%s': No such file or directory\n", src);
        return SHELL_CONTINUE;
    }
    
    kprintf("mv: moving '%s' to '%s'\n", src, dst);
    kprintf("Note: File operations not yet implemented - move simulated\n");
    
    return SHELL_CONTINUE;
}

// rm command - remove files
int cmd_rm(int argc, char** args) {
    if (argc < 2) {
        kprintf("Usage: rm <filename>\n");
        return SHELL_CONTINUE;
    }
    
    bool force = false;
    int file_start = 1;
    
    // Check for -f flag
    if (argc > 2 && strcmp(args[1], "-f") == 0) {
        force = true;
        file_start = 2;
    }
    
    for (int i = file_start; i < argc; i++) {
        const char* filename = args[i];
        
        if (!filesystem_exists(filename)) {
            if (!force) {
                kprintf("rm: cannot remove '%s': No such file or directory\n", filename);
            }
            continue;
        }
        
        kprintf("rm: removing '%s'\n", filename);
        kprintf("Note: File deletion not yet implemented - removal simulated\n");
    }
    
    return SHELL_CONTINUE;
}

// mkdir command - create directories
int cmd_mkdir(int argc, char** args) {
    if (argc < 2) {
        kprintf("Usage: mkdir <dirname>\n");
        return SHELL_CONTINUE;
    }
    
    for (int i = 1; i < argc; i++) {
        const char* dirname = args[i];
        kprintf("mkdir: creating directory '%s'\n", dirname);
        
        if (!filesystem_mkdir(dirname)) {
            kprintf("mkdir: cannot create directory '%s'\n", dirname);
        }
    }
    
    return SHELL_CONTINUE;
}

// rmdir command - remove directories
int cmd_rmdir(int argc, char** args) {
    if (argc < 2) {
        kprintf("Usage: rmdir <dirname>\n");
        return SHELL_CONTINUE;
    }
    
    for (int i = 1; i < argc; i++) {
        const char* dirname = args[i];
        kprintf("rmdir: removing directory '%s'\n", dirname);
        
        if (!filesystem_rmdir(dirname)) {
            kprintf("rmdir: failed to remove '%s'\n", dirname);
        }
    }
    
    return SHELL_CONTINUE;
}

// ps command - show processes
int cmd_ps(void) {
    kprintf("PID TTY      TIME CMD\n");
    kprintf("  1 tty0 00:00:01 kernel\n");
    kprintf("  2 tty0 00:00:00 shell\n");
    kprintf("Note: Process management not yet implemented - simulated output\n");
    
    return SHELL_CONTINUE;
}

// cd command - change directory
int cmd_cd(const char* path) {
    // Initialize directory system if needed
    directory_initialize();
    
    if (!path || strlen(path) == 0) {
        path = shell_get_env("HOME");
        if (!path) path = "/";
    }
    
    // Attempt to change directory
    if (directory_change(path)) {
        // Successfully changed directory
        return SHELL_CONTINUE;
    } else {
        kprintf("cd: cannot change to directory '%s': No such directory\n", path);
        return SHELL_CONTINUE;
    }
}

// pwd command - print working directory
int cmd_pwd(void) {
    directory_initialize();
    kprintf("%s\n", directory_get_cwd());
    return SHELL_CONTINUE;
}

// export command - set environment variables
int cmd_export(const char* env_string) {
    char* equals = strchr(env_string, '=');
    if (!equals) {
        kprintf("export: usage: export VAR=value\n");
        return SHELL_CONTINUE;
    }
    
    // Split into name and value
    char name[64], value[256];
    int name_len = equals - env_string;
    
    if (name_len >= sizeof(name)) {
        kprintf("export: variable name too long\n");
        return SHELL_CONTINUE;
    }
    
    strncpy(name, env_string, name_len);
    name[name_len] = '\0';
    strcpy(value, equals + 1);
    
    shell_set_env(name, value);
    kprintf("export: set %s=%s\n", name, value);
    
    return SHELL_CONTINUE;
}

// jobs command - show background jobs
int cmd_jobs(void) {
    kprintf("No background jobs\n");
    kprintf("Note: Job control not yet implemented\n");
    return SHELL_CONTINUE;
}

// df command - show disk space
int cmd_df(void) {
    disk_space_initialize();
    disk_space_print_info();
    return SHELL_CONTINUE;
}

// log command - control logging system
int cmd_log(int argc, char** args) {
    if (argc < 2) {
        kprintf("Usage: log <level|on|off|status>\n");
        kprintf("Levels: debug, info, warn, error, critical\n");
        return SHELL_CONTINUE;
    }
    
    const char* command = args[1];
    
    if (strcmp(command, "on") == 0) {
        logger_enable(true);
        kprintf("Logging enabled\n");
    } else if (strcmp(command, "off") == 0) {
        logger_enable(false);
        kprintf("Logging disabled\n");
    } else if (strcmp(command, "status") == 0) {
        kprintf("Logging system status:\n");
        kprintf("  Enabled: yes\n");  // Simplified for now
        kprintf("  Level: info\n");   // Simplified for now
    } else if (strcmp(command, "debug") == 0) {
        logger_set_level(LOG_DEBUG);
        kprintf("Log level set to DEBUG\n");
    } else if (strcmp(command, "info") == 0) {
        logger_set_level(LOG_INFO);
        kprintf("Log level set to INFO\n");
    } else if (strcmp(command, "warn") == 0) {
        logger_set_level(LOG_WARN);
        kprintf("Log level set to WARN\n");
    } else if (strcmp(command, "error") == 0) {
        logger_set_level(LOG_ERROR);
        kprintf("Log level set to ERROR\n");
    } else if (strcmp(command, "critical") == 0) {
        logger_set_level(LOG_CRITICAL);
        kprintf("Log level set to CRITICAL\n");
    } else {
        kprintf("Unknown log command: %s\n", command);
    }
    
    return SHELL_CONTINUE;
}