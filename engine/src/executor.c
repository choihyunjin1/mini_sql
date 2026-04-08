/* Statement execution against CSV-backed tables. */
#include <stdio.h>

#include "common.h"
#include "executor.h"
#include "storage.h"

static int execute_insert(const InsertStatement *stmt)
{
    FILE *file;
    char path[MAX_LINE_LEN];
    char header_columns[MAX_COLUMNS][MAX_IDENTIFIER_LEN];
    char row_values[MAX_COLUMNS][MAX_VALUE_LEN];
    int header_count = 0;
    int used_columns[MAX_COLUMNS] = {0};
    int header_index;
    int value_index;

    if (!load_header_columns(stmt->table, header_columns, &header_count))
    {
        fprintf(stderr, "table '%s' does not exist or has an invalid header.\n", stmt->table);
        return 0;
    }

    for (header_index = 0; header_index < header_count; header_index++)
    {
        row_values[header_index][0] = '\0';
    }

    /* Reorder the incoming values so the appended row follows the CSV header order. */
    for (value_index = 0; value_index < stmt->column_count; value_index++)
    {
        header_index = find_column_index(header_columns, header_count, stmt->columns[value_index]);
        if (header_index < 0)
        {
            fprintf(stderr, "unknown column '%s' for table '%s'.\n", stmt->columns[value_index], stmt->table);
            return 0;
        }

        if (used_columns[header_index])
        {
            fprintf(stderr, "duplicate column '%s' in INSERT.\n", stmt->columns[value_index]);
            return 0;
        }

        if (!copy_with_limit(row_values[header_index], MAX_VALUE_LEN, stmt->values[value_index]))
        {
            fprintf(stderr, "value is too long for column '%s'.\n", stmt->columns[value_index]);
            return 0;
        }

        used_columns[header_index] = 1;
    }

    build_table_path(stmt->table, path, sizeof(path));
    file = fopen(path, "a+");
    if (file == NULL)
    {
        fprintf(stderr, "failed to open table file '%s'.\n", path);
        return 0;
    }

    if (fseek(file, 0, SEEK_END) == 0)
    {
        long file_size = ftell(file);
        if (file_size > 0)
        {
            int last_char;

            if (fseek(file, -1, SEEK_END) != 0)
            {
                fclose(file);
                fprintf(stderr, "failed to inspect table file '%s'.\n", path);
                return 0;
            }

            last_char = fgetc(file);
            if (last_char != '\n' && last_char != '\r')
            {
                fputc('\n', file);
            }
        }
    }

    for (header_index = 0; header_index < header_count; header_index++)
    {
        if (header_index > 0)
        {
            fputc(',', file);
        }

        write_csv_field(file, row_values[header_index]);
    }

    fputc('\n', file);
    fclose(file);

    printf("1 row inserted into %s.\n", stmt->table);
    return 1;
}

static void print_selected_fields(char fields[MAX_COLUMNS][MAX_VALUE_LEN],
                                  int field_count,
                                  const int selected_indices[MAX_COLUMNS],
                                  int selected_count)
{
    int index;

    for (index = 0; index < selected_count; index++)
    {
        int selected = selected_indices[index];
        const char *value = "";

        if (selected >= 0 && selected < field_count)
        {
            value = fields[selected];
        }

        if (index > 0)
        {
            printf(" | ");
        }

        printf("%s", value);
    }

    printf("\n");
}

static int execute_select(const SelectStatement *stmt)
{
    FILE *file;
    char path[MAX_LINE_LEN];
    char line[MAX_LINE_LEN];
    char header_columns[MAX_COLUMNS][MAX_IDENTIFIER_LEN];
    char row_values[MAX_COLUMNS][MAX_VALUE_LEN];
    int header_count = 0;
    int selected_indices[MAX_COLUMNS];
    int selected_count = 0;
    int row_count = 0;
    int index;

    if (!load_header_columns(stmt->table, header_columns, &header_count))
    {
        fprintf(stderr, "table '%s' does not exist or has an invalid header.\n", stmt->table);
        return 0;
    }

    if (stmt->select_all)
    {
        for (index = 0; index < header_count; index++)
        {
            selected_indices[index] = index;
        }

        selected_count = header_count;
    }
    else
    {
        for (index = 0; index < stmt->column_count; index++)
        {
            int header_index = find_column_index(header_columns, header_count, stmt->columns[index]);
            if (header_index < 0)
            {
                fprintf(stderr, "unknown column '%s' in SELECT.\n", stmt->columns[index]);
                return 0;
            }

            selected_indices[index] = header_index;
        }

        selected_count = stmt->column_count;
    }

    build_table_path(stmt->table, path, sizeof(path));
    file = fopen(path, "r");
    if (file == NULL)
    {
        fprintf(stderr, "failed to open table file '%s'.\n", path);
        return 0;
    }

    if (fgets(line, sizeof(line), file) == NULL)
    {
        fclose(file);
        fprintf(stderr, "table '%s' is empty.\n", stmt->table);
        return 0;
    }

    for (index = 0; index < selected_count; index++)
    {
        if (index > 0)
        {
            printf(" | ");
        }

        printf("%s", header_columns[selected_indices[index]]);
    }

    printf("\n");

    while (fgets(line, sizeof(line), file) != NULL)
    {
        int field_count = 0;

        if (is_blank_line(line))
        {
            continue;
        }

        if (!parse_csv_line(line, row_values, &field_count))
        {
            fclose(file);
            fprintf(stderr, "failed to parse a row from table '%s'.\n", stmt->table);
            return 0;
        }

        print_selected_fields(row_values, field_count, selected_indices, selected_count);
        row_count++;
    }

    fclose(file);
    printf("%d row(s)\n", row_count);
    return 1;
}

int execute_statement(const Statement *statement)
{
    if (statement->type == STMT_INSERT)
    {
        return execute_insert(&statement->as.insert_stmt);
    }

    return execute_select(&statement->as.select_stmt);
}
