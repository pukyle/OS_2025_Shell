#ifndef BUILTIN_H
#define BUILTIN_H

#include "../include/command.h"

// Check if the command is a built-in
int searchBuiltInCommand(struct cmd_node *cmd);

// Execute the found built-in command
int execBuiltInCommand(int index, struct cmd_node *cmd);

// Built-in function prototypes
int pwd(char **args);
int help(char **args);
int cd(char **args);
int echo(char **args);
int exit_shell(char **args);
int record(char **args);

// Arrays for mapping command names to functions
extern const char *builtin_str[];
extern const int (*builtin_func[]) (char **);

// Helper to get the number of built-ins
extern int num_builtins();

#endif