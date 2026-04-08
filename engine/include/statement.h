#ifndef STATEMENT_H
#define STATEMENT_H

#define MAX_COLUMNS 32
#define MAX_IDENTIFIER_LEN 64
#define MAX_VALUE_LEN 256
#define MAX_LINE_LEN 4096

typedef enum
{
    STMT_INSERT,
    STMT_SELECT
} StatementType;

typedef struct
{
    char table[MAX_IDENTIFIER_LEN];
    int column_count;
    char columns[MAX_COLUMNS][MAX_IDENTIFIER_LEN];
    int value_count;
    char values[MAX_COLUMNS][MAX_VALUE_LEN];
} InsertStatement;

typedef struct
{
    char table[MAX_IDENTIFIER_LEN];
    int select_all;
    int column_count;
    char columns[MAX_COLUMNS][MAX_IDENTIFIER_LEN];
} SelectStatement;

typedef struct
{
    StatementType type;
    union
    {
        InsertStatement insert_stmt;
        SelectStatement select_stmt;
    } as;
} Statement;

#endif
