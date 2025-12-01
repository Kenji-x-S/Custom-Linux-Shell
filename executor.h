#ifndef EXECUTOR_H
#define EXECUTOR_H

#include "parser.h"

// Executes a parsed command line
// Returns 1 if the command is running in background (ownership transferred)
// Returns 0 if the command finished (caller should free)
int execute_line(Command *cmd);

#endif // EXECUTOR_H
