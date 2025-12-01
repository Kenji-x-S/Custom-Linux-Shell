#include "parser.h"
#include "utils.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// Helper to add a token
static void add_token(Command *cmd, char *token) {
    cmd->argv = xrealloc(cmd->argv, sizeof(char*) * (cmd->argc + 2));
    cmd->argv[cmd->argc] = token;
    cmd->argv[cmd->argc + 1] = NULL;
    cmd->argc++;
}

static Command *create_command() {
    Command *cmd = xmalloc(sizeof(Command));
    cmd->argv = xmalloc(sizeof(char*));
    cmd->argv[0] = NULL;
    cmd->argc = 0;
    cmd->infile = NULL;
    cmd->outfile = NULL;
    cmd->append_out = 0;
    cmd->background = 0;
    cmd->next = NULL;
    return cmd;
}

void free_commands(Command *cmd) {
    while (cmd) {
        Command *next = cmd->next;
        for (int i = 0; i < cmd->argc; i++) {
            free(cmd->argv[i]);
        }
        free(cmd->argv);
        if (cmd->infile) free(cmd->infile);
        if (cmd->outfile) free(cmd->outfile);
        free(cmd);
        cmd = next;
    }
}

// Reads the next token from string *p, updates *p
// Handles $VAR expansion
static char *get_token(char **p_ptr) {
    char *p = *p_ptr;
    while (isspace((unsigned char)*p)) p++;

    if (*p == '\0') return NULL;

    char buffer[4096];
    int buf_idx = 0;
    int in_quote = 0;
    int escaped = 0;

    // Check for $VAR immediate expansion (simple case: $VAR at start of token)
    if (*p == '$' && *(p+1) && !isspace((unsigned char)*(p+1))) {
        p++; // Skip $
        while (*p && (isalnum((unsigned char)*p) || *p == '_')) {
            buffer[buf_idx++] = *p++;
        }
        buffer[buf_idx] = '\0';
        *p_ptr = p;
        
        char *val = getenv(buffer);
        return val ? xstrdup(val) : xstrdup("");
    }

    while (*p) {
        if (!in_quote && !escaped && (isspace((unsigned char)*p) || *p == '|' || *p == '<' || *p == '>' || *p == '&')) {
            break;
        }

        if (escaped) {
            buffer[buf_idx++] = *p;
            escaped = 0;
        } else if (*p == '\\') {
            escaped = 1;
        } else if (in_quote) {
            if ((in_quote == 1 && *p == '\'') || (in_quote == 2 && *p == '"')) {
                in_quote = 0;
            } else {
                buffer[buf_idx++] = *p;
            }
        } else if (*p == '\'' || *p == '"') {
            in_quote = (*p == '\'') ? 1 : 2;
        } else {
            buffer[buf_idx++] = *p;
        }
        p++;
    }
    buffer[buf_idx] = '\0';
    *p_ptr = p;
    return (buf_idx == 0) ? NULL : xstrdup(buffer);
}

Command *parse_input(char *line) {
    if (!line) return NULL;

    Command *head = create_command();
    Command *curr = head;
    char *p = line;

    while (*p) {
        while (isspace((unsigned char)*p)) p++;
        if (*p == '\0') break;

        // Check operators
        if (*p == '|') {
            p++;
            curr->next = create_command();
            curr = curr->next;
            continue;
        }
        if (*p == '&') {
            p++;
            curr->background = 1;
            continue;
        }
        if (*p == '<') {
            p++;
            curr->infile = get_token(&p);
            continue;
        }
        if (*p == '>') {
            p++;
            if (*p == '>') {
                curr->append_out = 1;
                p++;
            }
            curr->outfile = get_token(&p);
            continue;
        }

        // Normal argument
        char *token = get_token(&p);
        if (token) {
            add_token(curr, token);
        }
    }

    if (head->argc == 0 && head->next == NULL && !head->infile && !head->outfile) {
        free_commands(head);
        return NULL;
    }

    return head;
}

//newsaved
