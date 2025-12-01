#define _POSIX_C_SOURCE 200809L
#include "executor.h"
#include "builtins.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <string.h>

// Helper to determine if a command must run in parent (cd, exit, setenv)
static int is_shell_builtin(char *cmd) {
    if (!cmd) return 0;
    return (strcmp(cmd, "cd") == 0 || 
            strcmp(cmd, "exit") == 0 || 
            strcmp(cmd, "setenv") == 0 || 
            strcmp(cmd, "unsetenv") == 0);
}

// Helper to execute a single function inside a child process (or parent)
// Handles IO Redirection via dup2 logic
static int execute_single_command(Command *cmd, int in_fd, int out_fd) {
    // 1. Handle Redirection
    if (cmd->infile) {
        int fd = open(cmd->infile, O_RDONLY);
        if (fd < 0) {
            perror(cmd->infile);
            return 1;
        }
        if (dup2(fd, STDIN_FILENO) < 0) { perror("dup2 in"); return 1; }
        close(fd);
    } else if (in_fd != STDIN_FILENO) {
        if (dup2(in_fd, STDIN_FILENO) < 0) { perror("dup2 pipe in"); return 1; }
        close(in_fd);
    }

    if (cmd->outfile) {
        int flags = O_WRONLY | O_CREAT | (cmd->append_out ? O_APPEND : O_TRUNC);
        int fd = open(cmd->outfile, flags, 0644);
        if (fd < 0) {
            perror(cmd->outfile);
            return 1;
        }
        if (dup2(fd, STDOUT_FILENO) < 0) { perror("dup2 out"); return 1; }
        close(fd);
    } else if (out_fd != STDOUT_FILENO) {
        if (dup2(out_fd, STDOUT_FILENO) < 0) { perror("dup2 pipe out"); return 1; }
        close(out_fd);
    }

    // 2. Find and Run
    cmd_func_t func = find_command(cmd->argv[0]);
    if (!func) {
        fprintf(stderr, "mysh: command not found: %s\n", cmd->argv[0]);
        return 127;
    }

    // Execute using standard streams (since we dup2'd them)
    return func(cmd->argc, cmd->argv, stdin, stdout, stderr);
}

// Executes a pipeline
static void execute_pipeline(Command *head) {
    if (!head) return;

    // Special Case: Single Shell Builtin (cd, export)
    // Must run in parent to affect shell state
    if (!head->next && is_shell_builtin(head->argv[0])) {
        // Save stdio
        int saved_stdout = dup(STDOUT_FILENO);
        int saved_stdin = dup(STDIN_FILENO);
        
        execute_single_command(head, STDIN_FILENO, STDOUT_FILENO);
        
        // Restore stdio (important if redirection happened)
        dup2(saved_stdout, STDOUT_FILENO);
        dup2(saved_stdin, STDIN_FILENO);
        close(saved_stdout);
        close(saved_stdin);
        return;
    }

    int pipefd[2];
    int prev_fd = STDIN_FILENO;
    pid_t pids[1024]; // Limit process count
    int pid_count = 0;

    Command *curr = head;
    while (curr) {
        int next_fd = STDOUT_FILENO;
        
        if (curr->next) {
            if (pipe(pipefd) < 0) {
                perror("pipe");
                return;
            }
            next_fd = pipefd[1];
        }

        pid_t pid = fork();
        if (pid == 0) {
            // Child
            if (curr->next) close(pipefd[0]); // Close read end of new pipe
            
            int ret = execute_single_command(curr, prev_fd, next_fd);
            exit(ret);
        } else if (pid < 0) {
            perror("fork");
            return;
        }

        // Parent
        pids[pid_count++] = pid;
        
        if (prev_fd != STDIN_FILENO) close(prev_fd);
        if (next_fd != STDOUT_FILENO) close(next_fd);
        
        if (curr->next) {
            prev_fd = pipefd[0]; // Save read end for next command
        }

        curr = curr->next;
    }

    // Wait for all children
    for (int i = 0; i < pid_count; i++) {
        waitpid(pids[i], NULL, 0);
    }
}

int execute_line(Command *cmd) {
    if (!cmd) return 0;

    // Check background flag on the last command
    Command *last = cmd;
    while (last->next) last = last->next;

    if (last->background) {
        pid_t pid = fork();
        if (pid == 0) {
            // Grandchild process runs the pipeline
            // Redirect stdin to /dev/null so it doesn't fight for input
            int nullfd = open("/dev/null", O_RDONLY);
            dup2(nullfd, STDIN_FILENO);
            close(nullfd);

            execute_pipeline(cmd);
            free_commands(cmd);
            exit(0);
        } else {
            printf("[Background PID: %d]\n", pid);
            return 1; // Ownership transferred
        }
    } else {
        execute_pipeline(cmd);
        return 0;
    }
}

//saved
