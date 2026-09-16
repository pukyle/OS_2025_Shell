#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <unistd.h>
#include <string.h>
#include <sys/types.h>
#include <dirent.h>
#include <fcntl.h>
#include <errno.h> 
#include "../include/builtin.h"

// ======================= Helper Functions =======================

/**
 * @brief 
 * Check if a command is a built-in command.
 */
int searchBuiltInCommand(struct cmd_node *cmd)
{
    if (!cmd || !cmd->args[0]) return -1;

    int count = num_builtins();
    for (int i = 0; i < count; ++i) {
        if (strcmp(cmd->args[0], builtin_str[i]) == 0) {
            return i;
        }
    }
    return -1;
}

/**
 * @brief Execute the corresponding built-in function.
 */
int execBuiltInCommand(int index, struct cmd_node *cmd) {
    // Validate index and execute using function pointer
    if (index < 0 || index >= num_builtins()) return -1;
    return (*builtin_func[index])(cmd->args);
}

// ======================= Built-in Implementations =======================

int help(char **args)
{
    // Custom welcome message and help list
    printf("\n");
    printf("  === Welcome to MyShell (OS Lab 2) ===\n");
    printf("  Type program names and arguments, then hit enter.\n");
    printf("  The following are built-in commands you can use:\n");
    printf("\n");
    
    for (int i = 0; i < num_builtins(); i++) {
        printf("    -> %s\n", builtin_str[i]);
    }
    
    printf("\n  Use the 'man' command for information on other programs.\n");
    printf("  ========================================\n\n");
    return 1;
}

// ======================= requirement 2.1 =======================
int cd(char **args)
{
    // If no path is provided, print an error message
    if (args[1] == NULL) {
        fprintf(stderr, "MyShell: cd: missing argument\n");
    } else {
        // Attempt to change directory
        if (chdir(args[1]) != 0) {
            // Print error with custom prefix and reason
            fprintf(stderr, "MyShell: cd: %s: %s\n", args[1], strerror(errno));
        }
    }
    return 1;
}
// ===============================================================

int pwd(char **args)
{
    char buffer[BUF_SIZE];
    // Retrieve and print current working directory
    if (getcwd(buffer, sizeof(buffer)) != NULL) {
        printf("%s\n", buffer);
    } else {
        perror("MyShell: pwd failed");
    }
    return 1;
}

int echo(char **args)
{
    bool no_newline = false;
    int start_index = 1;

    // Check for the "-n" flag (no newline)
    if (args[1] && strcmp(args[1], "-n") == 0) {
        no_newline = true;
        start_index = 2;
    }

    // Loop through and print arguments
    for (int i = start_index; args[i] != NULL; ++i) {
        printf("%s", args[i]);
        // Add a space if it's not the last argument
        if (args[i + 1] != NULL) {
            printf(" ");
        }
    }

    if (!no_newline) {
        printf("\n");
    }

    return 1;
}

int exit_shell(char **args)
{
    printf("Exiting MyShell... Goodbye!\n");
    return 0; // Returning 0 terminates the main loop in shell.c
}

int record(char **args)
{
    // Print command history with index [N]
    if (history_count < MAX_RECORD_NUM) {
        for (int i = 0; i < history_count; ++i) {
            printf("[%d] %s\n", i + 1, history[i]);
        }
    } else {
        // Handle circular buffer display
        int start = history_count % MAX_RECORD_NUM;
        for (int i = 0; i < MAX_RECORD_NUM; ++i) {
            int idx = (start + i) % MAX_RECORD_NUM;
            printf("[%d] %s\n", (history_count - MAX_RECORD_NUM + i + 1), history[idx]);
        }
    }
    return 1;
}

// ======================= Function Mappings =======================

const char *builtin_str[] = {
    "help",
    "cd",
    "pwd",
    "echo",
    "exit",
    "record",
};

const int (*builtin_func[]) (char **) = {
    &help,
    &cd,
    &pwd,
    &echo,
    &exit_shell,
    &record,
};

int num_builtins() {
    return sizeof(builtin_str) / sizeof(char *);
}