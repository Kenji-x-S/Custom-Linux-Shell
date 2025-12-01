#ifndef UTILS_H
#define UTILS_H

#include <stddef.h>
#include <stdio.h>

// Memory management wrappers
void *xmalloc(size_t size);
void *xrealloc(void *ptr, size_t size);
char *xstrdup(const char *s);

// String manipulation
char *trim_whitespace(char *str);

// Input
char *read_line(FILE *stream);

#endif // UTILS_H
