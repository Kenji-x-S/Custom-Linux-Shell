#define _POSIX_C_SOURCE 200809L
#include "builtins.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <dirent.h>
#include <errno.h>
#include <ctype.h>

typedef struct {
    const char *name;
    cmd_func_t func;
    const char *desc; 
} CmdEntry;

int builtin_help(int argc, char **argv, FILE *in, FILE *out, FILE *err);

static CmdEntry commands[] = {
    {"help",     builtin_help,     "List all available commands"},
    {"cd",       builtin_cd,       "Change directory"},
    {"pwd",      builtin_pwd,      "Print current working directory"},
    {"mkdir",    builtin_mkdir,    "Create a new directory"},
    {"rmdir",    builtin_rmdir,    "Remove an empty directory"},
    {"ls",       cmd_ls,           "List files in directory"},
    {"cat",      cmd_cat,          "Print file contents"},
    {"echo",     builtin_echo,     "Print arguments to screen"},
    {"touch",    builtin_touch,    "Create an empty file"},
    {"rm",       cmd_rm,           "Remove a file"},
    {"cp",       cmd_cp,           "Copy source file to destination"},
    {"grep",     cmd_grep,         "Search for a pattern in file/input"},
    {"wc",       cmd_wc,           "Count lines, words, and characters"},
    {"setenv",   builtin_setenv,   "Set an environment variable"},
    {"unsetenv", builtin_unsetenv, "Unset an environment variable"},
    {"exit",     builtin_exit,     "Exit the shell"},
    {NULL, NULL, NULL}
};

cmd_func_t find_command(const char *name) {
    if (!name) return NULL;
    for (int i = 0; commands[i].name; i++) {
        if (strcmp(commands[i].name, name) == 0) {
            return commands[i].func;
        }
    }
    return NULL;
}

int builtin_help(int argc, char **argv, FILE *in, FILE *out, FILE *err) {
    (void)argc; (void)argv; (void)in; (void)err;
    
    fprintf(out, "mysh: Custom Shell Help\n");
    fprintf(out, "-----------------------\n");
    
    // Iterate through the commands array
    for (int i = 0; commands[i].name; i++) {
        fprintf(out, "%-10s %s\n", commands[i].name, commands[i].desc);
    }
    
    fprintf(out, "%-10s %s\n", "history", "Show command history");
    
    return 0;
}



int builtin_cd(int argc, char **argv, FILE *in, FILE *out, FILE *err) {
    (void)in; (void)out;
    char *path;
    if (argc < 2) {
        path = getenv("HOME");
        if (!path) {
            fprintf(err, "cd: HOME not set\n");
            return 1;
        }
    } else {
        path = argv[1];
    }
    if (chdir(path) != 0) {
        perror("cd");
        return 1;
    }
    return 0;
}

int builtin_pwd(int argc, char **argv, FILE *in, FILE *out, FILE *err) {
    (void)argc; (void)argv; (void)in; (void)err;
    char cwd[4096];
    if (getcwd(cwd, sizeof(cwd))) {
        fprintf(out, "%s\n", cwd);
    } else {
        perror("pwd");
        return 1;
    }
    return 0;
}

int builtin_mkdir(int argc, char **argv, FILE *in, FILE *out, FILE *err) {
    (void)in; (void)out;
    if (argc < 2) {
        fprintf(err, "usage: mkdir <dir>\n");
        return 1;
    }
    for (int i = 1; i < argc; i++) {
        if (mkdir(argv[i], 0755) != 0) {
            perror("mkdir");
            return 1;
        }
    }
    return 0;
}

int builtin_rmdir(int argc, char **argv, FILE *in, FILE *out, FILE *err) {
    (void)in; (void)out;
    if (argc < 2) {
        fprintf(err, "usage: rmdir <dir>\n");
        return 1;
    }
    for (int i = 1; i < argc; i++) {
        if (rmdir(argv[i]) != 0) {
            perror("rmdir");
            return 1;
        }
    }
    return 0;
}

int builtin_echo(int argc, char **argv, FILE *in, FILE *out, FILE *err) {
    (void)in; (void)err;
    for (int i = 1; i < argc; i++) {
        fprintf(out, "%s%s", argv[i], (i < argc - 1) ? " " : "");
    }
    fprintf(out, "\n");
    return 0;
}

int builtin_touch(int argc, char **argv, FILE *in, FILE *out, FILE *err) {
    (void)in; (void)out;
    if (argc < 2) {
        fprintf(err, "usage: touch <file>\n");
        return 1;
    }
    for (int i = 1; i < argc; i++) {
        FILE *f = fopen(argv[i], "a");
        if (f) {
            fclose(f);
        } else {
            perror("touch");
            return 1;
        }
    }
    return 0;
}

int builtin_exit(int argc, char **argv, FILE *in, FILE *out, FILE *err) {
    (void)argc; (void)argv; (void)in; (void)out; (void)err;
    exit(0);
    return 0;
}

int builtin_setenv(int argc, char **argv, FILE *in, FILE *out, FILE *err) {
    (void)in; (void)out;
    if (argc < 3) {
        fprintf(err, "usage: setenv <var> <value>\n");
        return 1;
    }
    if (setenv(argv[1], argv[2], 1) != 0) {
        perror("setenv");
        return 1;
    }
    return 0;
}

int builtin_unsetenv(int argc, char **argv, FILE *in, FILE *out, FILE *err) {
    (void)in; (void)out;
    if (argc < 2) {
        fprintf(err, "usage: unsetenv <var>\n");
        return 1;
    }
    if (unsetenv(argv[1]) != 0) {
        perror("unsetenv");
        return 1;
    }
    return 0;
}

// --- Internal Commands ---

int cmd_ls(int argc, char **argv, FILE *in, FILE *out, FILE *err) {
    (void)in; (void)err;
    const char *path = ".";
    if (argc > 1) path = argv[1];

    DIR *d = opendir(path);
    if (!d) {
        perror("ls");
        return 1;
    }

    struct dirent *dir;
    while ((dir = readdir(d)) != NULL) {
        if (dir->d_name[0] == '.' && strcmp(dir->d_name, ".") != 0 && strcmp(dir->d_name, "..") != 0) continue; 
        
        struct stat st;
        char full_path[4096];
        snprintf(full_path, sizeof(full_path), "%s/%s", path, dir->d_name);
        
        if (stat(full_path, &st) == 0) {
            if (S_ISDIR(st.st_mode)) {
                fprintf(out, "\033[1;34m%s/\033[0m\n", dir->d_name);
            } else if (st.st_mode & S_IXUSR) {
                fprintf(out, "\033[1;32m%s*\033[0m\n", dir->d_name);
            } else {
                fprintf(out, "%s\n", dir->d_name);
            }
        } else {
            fprintf(out, "%s\n", dir->d_name);
        }
    }
    closedir(d);
    return 0;
}

int cmd_cat(int argc, char **argv, FILE *in, FILE *out, FILE *err) {
    (void)err;
    if (argc < 2) {
        char buf[1024];
        size_t n;
        while ((n = fread(buf, 1, sizeof(buf), in)) > 0) {
            fwrite(buf, 1, n, out);
        }
        return 0;
    }
    for (int i = 1; i < argc; i++) {
        FILE *f = fopen(argv[i], "r");
        if (!f) { perror("cat"); continue; }
        char buf[1024];
        size_t n;
        while ((n = fread(buf, 1, sizeof(buf), f)) > 0) {
            fwrite(buf, 1, n, out);
        }
        fclose(f);
    }
    return 0;
}

int cmd_grep(int argc, char **argv, FILE *in, FILE *out, FILE *err) {
    if (argc < 2) {
        fprintf(err, "usage: grep <pattern> [file]\n");
        return 1;
    }
    const char *pattern = argv[1];
    if (argc == 2) {
        char *line = NULL;
        size_t len = 0;
        while (getline(&line, &len, in) != -1) {
            if (strstr(line, pattern)) fprintf(out, "%s", line);
        }
        free(line);
    } else {
        for (int i = 2; i < argc; i++) {
            FILE *f = fopen(argv[i], "r");
            if (!f) { perror("grep"); continue; }
            char *line = NULL;
            size_t len = 0;
            while (getline(&line, &len, f) != -1) {
                if (strstr(line, pattern)) fprintf(out, "%s", line);
            }
            free(line);
            fclose(f);
        }
    }
    return 0;
}

int cmd_cp(int argc, char **argv, FILE *in, FILE *out, FILE *err) {
    (void)in; (void)out;
    if (argc < 3) {
        fprintf(err, "usage: cp <src> <dst>\n");
        return 1;
    }
    FILE *src = fopen(argv[1], "rb");
    if (!src) { perror("cp: src"); return 1; }
    FILE *dst = fopen(argv[2], "wb");
    if (!dst) { perror("cp: dst"); fclose(src); return 1; }
    char buf[4096];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), src)) > 0) fwrite(buf, 1, n, dst);
    fclose(src); fclose(dst);
    return 0;
}

int cmd_rm(int argc, char **argv, FILE *in, FILE *out, FILE *err) {
    (void)in; (void)out;
    if (argc < 2) { fprintf(err, "usage: rm <file>\n"); return 1; }
    for (int i = 1; i < argc; i++) {
        if (unlink(argv[i]) != 0) { perror("rm"); return 1; }
    }
    return 0;
}

int cmd_wc(int argc, char **argv, FILE *in, FILE *out, FILE *err) {
    (void)err;
    FILE *f = in;
    int from_file = 0;

    if (argc > 1) {
        f = fopen(argv[1], "r");
        if (!f) { perror("wc"); return 1; }
        from_file = 1;
    }

    int lines = 0, words = 0, bytes = 0;
    int c;
    int in_word = 0;

    while ((c = fgetc(f)) != EOF) {
        bytes++;
        if (c == '\n') lines++;
        if (isspace(c)) {
            in_word = 0;
        } else if (!in_word) {
            in_word = 1;
            words++;
        }
    }

    fprintf(out, "\t%d\t%d\t%d\n", lines, words, bytes);

    if (from_file) fclose(f);
    return 0;
}
// final
