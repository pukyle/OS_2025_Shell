#ifndef SHELL_H
#define SHELL_H

#include "command.h"

int execute_command(struct cmd_node *current_cmd, int input_fd, int output_fd);
int execute_pipeline(struct cmd *cmd);
void shell();

#endif