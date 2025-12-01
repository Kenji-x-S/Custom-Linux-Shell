#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <pwd.h>
#include <sys/types.h>
#include "parser.h"
#include "executor.h"
#include "utils.h"

#define HISTORY_SIZE 100

static char *history[HISTORY_SIZE];
static int history_count = 0;

void add_history(const char *line) {
    if (!line || strlen(line) == 0) return;
    
    if (history_count < HISTORY_SIZE) {
        history[history_count++] = xstrdup(line);
    } else {
        free(history[0]);
        for (int i = 1; i < HISTORY_SIZE; i++) {
            history[i-1] = history[i];
        }
        history[HISTORY_SIZE-1] = xstrdup(line);
    }
}

void print_history() {
    for (int i = 0; i < history_count; i++) {
        printf("%d %s\n", i + 1, history[i]);
    }
}

void handle_signal(int sig) {
    if (sig == SIGINT) {
        printf("\n");
        // We can't easily jump back to the prompt loop safely without sigsetjmp
        // But for a simple shell, just printing newline is often enough if we are in getline
        // However, getline might not return.
        // In a real shell, we'd use siglongjmp or just set a flag.
        // For this assignment, let's just print and let the loop continue if possible.
    } else if (sig == SIGTSTP) {
        printf("\n[Stopped]\n");
    }
}

void print_prompt() {
    char cwd[4096];
    if (!getcwd(cwd, sizeof(cwd))) {
        strcpy(cwd, "?");
    }
    
    const char *user = "user";
    struct passwd *pw = getpwuid(getuid());
    if (pw) {
        user = pw->pw_name;
    }

    // ANSI Colors: Green user, Blue cwd, Reset
    printf("\033[1;32m%s@mysh\033[0m:\033[1;34m%s\033[0m> ", user, cwd);
    fflush(stdout);
}

int main() {
    // Setup signals
    struct sigaction sa;
    sa.sa_handler = handle_signal;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0; // No SA_RESTART, so getline can be interrupted
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTSTP, &sa, NULL);

    while (1) {
        print_prompt();

        char *line = read_line(stdin);
        if (!line) {
            // EOF (Ctrl+D)
            printf("exit\n");
            break;
        }

        char *trimmed = trim_whitespace(line);
        if (strlen(trimmed) > 0) {
            add_history(trimmed);
            
            if (strcmp(trimmed, "history") == 0) {
                print_history();
            } else {
                Command *cmd = parse_input(trimmed);
                if (cmd) {
                    int bg = execute_line(cmd);
                    if (!bg) {
                        free_commands(cmd);
                    }
                }
            }
        }

        free(line);
    }

    // Cleanup history
    for (int i = 0; i < history_count; i++) {
        free(history[i]);
    }

    return 0;
}
