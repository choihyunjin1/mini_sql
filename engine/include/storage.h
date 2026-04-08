#ifndef STORAGE_H
#define STORAGE_H

#include <stdio.h>

#include "statement.h"

int find_column_index(char columns[MAX_COLUMNS][MAX_IDENTIFIER_LEN], int column_count, const char *target);
int parse_csv_line(const char *line, char fields[MAX_COLUMNS][MAX_VALUE_LEN], int *field_count);
void initialize_storage_root(const char *argv0);
void build_table_path(const char *table, char *buffer, size_t buffer_size);
int load_header_columns(const char *table, char columns[MAX_COLUMNS][MAX_IDENTIFIER_LEN], int *column_count);
void write_csv_field(FILE *file, const char *value);

#endif
