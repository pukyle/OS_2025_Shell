#ifndef COMMAND_H
#define COMMAND_H

#include <stdbool.h>

#define MAX_RECORD_NUM 16
#define BUF_SIZE 1024

// Structure to represent a single command
struct cmd_node {
    char **args;            // Arguments list
    int length;             // Number of arguments
    char *in_file;          // Input redirection file (<)
    char *out_file;         // Output redirection file (>)
    int in, out;            // File descriptors (Legacy support, generally unused in new impl)
    struct cmd_node *next;  // Pointer to the next command (for pipes)
};

// Structure to represent a parsed line (could be multiple commands connected by pipes)
struct cmd {
    struct cmd_node *head;  // Linked list head
    int pipe_num;           // Number of pipes
};

// Global history storage
extern char *history[MAX_RECORD_NUM];
extern int history_count;

// Function declarations
char *read_line();
struct cmd *split_line(char *line);
void test_cmd_struct(struct cmd *cmd);
void test_pipe_struct(struct cmd_node *pipe);

#endif