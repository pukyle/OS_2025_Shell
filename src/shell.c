#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <fcntl.h>
#include "../include/command.h"
#include "../include/builtin.h"

// ======================= requirement 2.2 & 2.3 =======================
/**
 * @brief 
 * Execute external command with integrated redirection handling.
 * Integrates the logic of the original 'redirection' and 'spawn_proc' functions.
 * * @param current_cmd Pointer to the current command node
 * @param input_fd The file descriptor to use for input (e.g., from a pipe)
 * @param output_fd The file descriptor to use for output (e.g., to a pipe)
 * @return int Execution status
 */
int execute_command(struct cmd_node *current_cmd, int input_fd, int output_fd)
{
    pid_t pid = fork();

    if (pid < 0) {
        perror("MyShell: Fork error");
        return -1;
    }

    if (pid == 0) {
        // === Child Process ===
        
        // 1. Handle Input Redirection
        // Priority: User specified file (<) > Pipe input
        if (current_cmd->in_file != NULL) {
            int fd = open(current_cmd->in_file, O_RDONLY);
            if (fd == -1) {
                perror("MyShell: Input file error");
                exit(EXIT_FAILURE);
            }
            dup2(fd, STDIN_FILENO);
            close(fd);
        } else if (input_fd != STDIN_FILENO) {
            dup2(input_fd, STDIN_FILENO);
        }

        // 2. Handle Output Redirection
        // Priority: User specified file (>) > Pipe output
        if (current_cmd->out_file != NULL) {
            // Open with Create and Truncate flags
            int fd = open(current_cmd->out_file, O_RDWR | O_CREAT | O_TRUNC, 0644);
            if (fd == -1) {
                perror("MyShell: Output file error");
                exit(EXIT_FAILURE);
            }
            dup2(fd, STDOUT_FILENO);
            close(fd);
        } else if (output_fd != STDOUT_FILENO) {
            dup2(output_fd, STDOUT_FILENO);
        }

        // 3. Close pipe ends that were passed in (cleanup)
        // We only need standard input/output now, so close the original fds
        if (input_fd != STDIN_FILENO) close(input_fd);
        if (output_fd != STDOUT_FILENO) close(output_fd);

        // 4. Execute command
        if (execvp(current_cmd->args[0], current_cmd->args) == -1) {
            fprintf(stderr, "MyShell: Command execution failed: %s\n", current_cmd->args[0]);
            exit(EXIT_FAILURE);
        }
    } else {
        // === Parent Process ===
        int status;
        // Wait for the child to finish
        do {
            waitpid(pid, &status, WUNTRACED);
        } while (!WIFEXITED(status) && !WIFSIGNALED(status));
    }
    return 1;
}
// ===============================================================


// ======================= requirement 2.4 =======================
/**
 * @brief 
 * Handles the execution of a pipeline of commands.
 * Uses a local variable 'prev_read_fd' to pass the pipe read-end to the next command,
 * avoiding the need to modify the cmd_node structure directly.
 * * @param cmd Command structure
 * @return int Status code
 */
int execute_pipeline(struct cmd *cmd)
{
    struct cmd_node *curr = cmd->head;
    int prev_read_fd = STDIN_FILENO; // Initially standard input
    int pipe_fds[2];

    while (curr != NULL) {
        bool has_next = (curr->next != NULL);
        int current_in = prev_read_fd;
        int current_out = STDOUT_FILENO;

        // If there is a next command, we need a pipe
        if (has_next) {
            if (pipe(pipe_fds) < 0) {
                perror("MyShell: Pipe failed");
                return 1;
            }
            current_out = pipe_fds[1]; // Write to this pipe
        }

        // Execute the current command with the determined fds
        execute_command(curr, current_in, current_out);

        // Parent Cleanup & Setup for next iteration
        if (prev_read_fd != STDIN_FILENO) {
            close(prev_read_fd); // Close the old read end
        }

        if (has_next) {
            close(current_out); // Parent doesn't write to pipe
            prev_read_fd = pipe_fds[0]; // Save read end for the next command
        }

        curr = curr->next;
    }
    return 1;
}
// ===============================================================


void shell()
{
    while (1) {
        printf(">>> $ ");
        char *buffer = read_line();
        if (buffer == NULL)
            continue;

        struct cmd *cmd = split_line(buffer);
        struct cmd_node *head = cmd->head;
        
        int status = -1;

        // Check if it's a built-in command (only if single command)
        if (head->next == NULL) {
            status = searchBuiltInCommand(head);
            if (status != -1) {
                // === Built-in Command Execution ===
                // Handle redirection for built-ins inline
                
                int saved_stdin = dup(STDIN_FILENO);
                int saved_stdout = dup(STDOUT_FILENO);
                int fd_in = -1, fd_out = -1;

                // Apply redirection if needed
                if (head->in_file) {
                    fd_in = open(head->in_file, O_RDONLY);
                    dup2(fd_in, STDIN_FILENO);
                }
                if (head->out_file) {
                    fd_out = open(head->out_file, O_RDWR | O_CREAT | O_TRUNC, 0644);
                    dup2(fd_out, STDOUT_FILENO);
                }

                // Execute Built-in
                status = execBuiltInCommand(status, head);

                // Restore Shell's Stdin/Stdout
                dup2(saved_stdin, STDIN_FILENO);
                dup2(saved_stdout, STDOUT_FILENO);
                close(saved_stdin);
                close(saved_stdout);
                if(fd_in != -1) close(fd_in);
                if(fd_out != -1) close(fd_out);
            } else {
                // === External Command (Single) ===
                status = execute_command(head, STDIN_FILENO, STDOUT_FILENO);
            }
        } else {
            // === Pipeline Execution ===
            status = execute_pipeline(cmd);
        }

        // Free memory
        while (cmd->head) {
            struct cmd_node *temp = cmd->head;
            cmd->head = cmd->head->next;
            free(temp->args);
            free(temp);
        }
        free(cmd);
        free(buffer);
        
        if (status == 0)
            break;
    }
}