/* CSV-backed table helpers. */
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "common.h"
#include "storage.h"

static char g_data_root[MAX_LINE_LEN] = "db";

int find_column_index(char columns[MAX_COLUMNS][MAX_IDENTIFIER_LEN], int column_count, const char *target)
{
    int index;

    for (index = 0; index < column_count; index++)
    {
        if (strcmp(columns[index], target) == 0)
        {
            return index;
        }
    }

    return -1;
}

int parse_csv_line(const char *line, char fields[MAX_COLUMNS][MAX_VALUE_LEN], int *field_count)
{
    int count = 0;
    size_t output_index = 0;
    int in_quotes = 0;
    const char *cursor = line;

    if (count >= MAX_COLUMNS)
    {
        return 0;
    }

    fields[count][0] = '\0';

    while (*cursor != '\0' && *cursor != '\n' && *cursor != '\r')
    {
        if (in_quotes)
        {
            if (*cursor == '"')
            {
                if (cursor[1] == '"')
                {
                    if (output_index + 1 >= MAX_VALUE_LEN)
                    {
                        return 0;
                    }

                    fields[count][output_index++] = '"';
                    cursor += 2;
                    continue;
                }

                in_quotes = 0;
                cursor++;
                continue;
            }

            if (output_index + 1 >= MAX_VALUE_LEN)
            {
                return 0;
            }

            fields[count][output_index++] = *cursor;
            cursor++;
            continue;
        }

        if (*cursor == '"')
        {
            in_quotes = 1;
            cursor++;
            continue;
        }

        if (*cursor == ',')
        {
            fields[count][output_index] = '\0';
            count++;

            if (count >= MAX_COLUMNS)
            {
                return 0;
            }

            output_index = 0;
            fields[count][0] = '\0';
            cursor++;
            continue;
        }

        if (output_index + 1 >= MAX_VALUE_LEN)
        {
            return 0;
        }

        fields[count][output_index++] = *cursor;
        cursor++;
    }

    if (in_quotes)
    {
        return 0;
    }

    fields[count][output_index] = '\0';
    *field_count = count + 1;
    return 1;
}

void initialize_storage_root(const char *argv0)
{
    char resolved_path[MAX_LINE_LEN];
    char *last_separator;

    if (_fullpath(resolved_path, argv0, sizeof(resolved_path)) == NULL)
    {
        return;
    }

    last_separator = strrchr(resolved_path, '\\');
    if (last_separator == NULL)
    {
        last_separator = strrchr(resolved_path, '/');
    }

    if (last_separator == NULL)
    {
        return;
    }

    *last_separator = '\0';

    if (snprintf(g_data_root, sizeof(g_data_root), "%s\\db", resolved_path) >= (int)sizeof(g_data_root))
    {
        copy_with_limit(g_data_root, sizeof(g_data_root), "db");
    }
}

void build_table_path(const char *table, char *buffer, size_t buffer_size)
{
    snprintf(buffer, buffer_size, "%s\\%s.csv", g_data_root, table);
}

/* Treat the CSV header row as the table schema for the current run. */
int load_header_columns(const char *table,
                        char columns[MAX_COLUMNS][MAX_IDENTIFIER_LEN],
                        int *column_count)
{
    FILE *file;
    char path[MAX_LINE_LEN];
    char line[MAX_LINE_LEN];
    char parsed[MAX_COLUMNS][MAX_VALUE_LEN];
    int parsed_count;
    int index;

    build_table_path(table, path, sizeof(path));
    file = fopen(path, "r");
    if (file == NULL)
    {
        return 0;
    }

    if (fgets(line, sizeof(line), file) == NULL)
    {
        fclose(file);
        return 0;
    }

    fclose(file);

    if (!parse_csv_line(line, parsed, &parsed_count))
    {
        return 0;
    }

    if (parsed_count <= 0 || parsed_count > MAX_COLUMNS)
    {
        return 0;
    }

    for (index = 0; index < parsed_count; index++)
    {
        trim_in_place(parsed[index]);
        if (!copy_with_limit(columns[index], MAX_IDENTIFIER_LEN, parsed[index]))
        {
            return 0;
        }
    }

    *column_count = parsed_count;
    return 1;
}

void write_csv_field(FILE *file, const char *value)
{
    int needs_quotes = 0;
    const char *cursor = value;

    while (*cursor != '\0')
    {
        if (*cursor == ',' || *cursor == '"' || *cursor == '\n' || *cursor == '\r')
        {
            needs_quotes = 1;
            break;
        }

        cursor++;
    }

    if (!needs_quotes)
    {
        fputs(value, file);
        return;
    }

    fputc('"', file);
    cursor = value;

    while (*cursor != '\0')
    {
        if (*cursor == '"')
        {
            fputc('"', file);
        }

        fputc(*cursor, file);
        cursor++;
    }

    fputc('"', file);
}
