#ifndef BUILTINS_H
#define BUILTINS_H

#include <stdio.h>


typedef int (*cmd_func_t)(int argc, char **argv, FILE *stdin_stream, FILE *stdout_stream, FILE *stderr_stream);


int builtin_cd(int argc, char **argv, FILE *in, FILE *out, FILE *err);
int builtin_pwd(int argc, char **argv, FILE *in, FILE *out, FILE *err);
int builtin_mkdir(int argc, char **argv, FILE *in, FILE *out, FILE *err);
int builtin_rmdir(int argc, char **argv, FILE *in, FILE *out, FILE *err);
int builtin_echo(int argc, char **argv, FILE *in, FILE *out, FILE *err);
int builtin_touch(int argc, char **argv, FILE *in, FILE *out, FILE *err);
int builtin_exit(int argc, char **argv, FILE *in, FILE *out, FILE *err);
int builtin_setenv(int argc, char **argv, FILE *in, FILE *out, FILE *err);
int builtin_unsetenv(int argc, char **argv, FILE *in, FILE *out, FILE *err);
int builtin_help(int argc, char **argv, FILE *in, FILE *out, FILE *err); // <--- NEW


int cmd_ls(int argc, char **argv, FILE *in, FILE *out, FILE *err);
int cmd_cat(int argc, char **argv, FILE *in, FILE *out, FILE *err);
int cmd_grep(int argc, char **argv, FILE *in, FILE *out, FILE *err);
int cmd_cp(int argc, char **argv, FILE *in, FILE *out, FILE *err);
int cmd_rm(int argc, char **argv, FILE *in, FILE *out, FILE *err);
int cmd_wc(int argc, char **argv, FILE *in, FILE *out, FILE *err);


cmd_func_t find_command(const char *name);

#endif // BUILTINS_H

//final change
