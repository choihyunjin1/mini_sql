#ifndef COMMON_H
#define COMMON_H

#include <stddef.h>

void skip_spaces(const char **cursor);
void trim_in_place(char *text);
int copy_with_limit(char *dest, size_t dest_size, const char *src);
int is_blank_line(const char *line);

#endif
