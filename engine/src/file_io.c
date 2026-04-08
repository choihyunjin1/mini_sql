/* File loading helpers for SQL input files. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"
#include "file_io.h"

char *read_text_file(const char *path)
{
    FILE *file;
    long file_size;
    size_t bytes_read;
    char *buffer;

    file = fopen(path, "rb");
    if (file == NULL)
    {
        return NULL;
    }

    if (fseek(file, 0, SEEK_END) != 0)
    {
        fclose(file);
        return NULL;
    }

    file_size = ftell(file);
    if (file_size < 0)
    {
        fclose(file);
        return NULL;
    }

    if (fseek(file, 0, SEEK_SET) != 0)
    {
        fclose(file);
        return NULL;
    }

    buffer = (char *)malloc((size_t)file_size + 1);
    if (buffer == NULL)
    {
        fclose(file);
        return NULL;
    }

    bytes_read = fread(buffer, 1, (size_t)file_size, file);
    buffer[bytes_read] = '\0';
    fclose(file);

    if (bytes_read >= 3 &&
        (unsigned char)buffer[0] == 0xEF &&
        (unsigned char)buffer[1] == 0xBB &&
        (unsigned char)buffer[2] == 0xBF)
    {
        memmove(buffer, buffer + 3, bytes_read - 2);
    }

    trim_in_place(buffer);
    return buffer;
}
