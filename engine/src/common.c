/* Shared helpers used across parsing, storage, and execution. */
#include <ctype.h>
#include <string.h>

#include "common.h"

void skip_spaces(const char **cursor)
{
    while (**cursor != '\0' && isspace((unsigned char)**cursor))
    {
        (*cursor)++;
    }
}

void trim_in_place(char *text)
{
    char *start = text;
    char *end;

    while (*start != '\0' && isspace((unsigned char)*start))
    {
        start++;
    }

    if (start != text)
    {
        memmove(text, start, strlen(start) + 1);
    }

    end = text + strlen(text);
    while (end > text && isspace((unsigned char)end[-1]))
    {
        end--;
    }

    *end = '\0';
}

int copy_with_limit(char *dest, size_t dest_size, const char *src)
{
    size_t length = strlen(src);

    if (length + 1 > dest_size)
    {
        return 0;
    }

    memcpy(dest, src, length + 1);
    return 1;
}

int is_blank_line(const char *line)
{
    while (*line != '\0')
    {
        if (!isspace((unsigned char)*line))
        {
            return 0;
        }

        line++;
    }

    return 1;
}
