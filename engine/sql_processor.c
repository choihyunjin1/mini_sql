/* CLI entrypoint for the minimal SQL processor. */
#include <stdio.h>
#include <stdlib.h>

#include "executor.h"
#include "file_io.h"
#include "parser.h"
#include "statement.h"
#include "storage.h"

int main(int argc, char *argv[])
{
    char *sql_text;
    Statement statement;

    if (argc != 2)
    {
        fprintf(stderr, "usage: %s <sql-file>\n", argv[0]);
        return 1;
    }

    initialize_storage_root(argv[0]);

    sql_text = read_text_file(argv[1]);
    if (sql_text == NULL)
    {
        fprintf(stderr, "failed to read SQL file '%s'.\n", argv[1]);
        return 1;
    }

    if (!parse_sql(sql_text, &statement))
    {
        fprintf(stderr, "failed to parse SQL: %s\n", sql_text);
        free(sql_text);
        return 1;
    }

    if (!execute_statement(&statement))
    {
        free(sql_text);
        return 1;
    }

    free(sql_text);
    return 0;
}
