/* Parser for the limited INSERT and SELECT grammar. */
#include <ctype.h>
#include <string.h>

#include "common.h"
#include "parser.h"

static int equals_ignore_case_char(char left, char right)
{
    return tolower((unsigned char)left) == tolower((unsigned char)right);
}

static int starts_with_keyword(const char *cursor, const char *keyword)
{
    size_t index;
    size_t keyword_len = strlen(keyword);

    for (index = 0; index < keyword_len; index++)
    {
        if (cursor[index] == '\0' || !equals_ignore_case_char(cursor[index], keyword[index]))
        {
            return 0;
        }
    }

    if (isalnum((unsigned char)cursor[keyword_len]) || cursor[keyword_len] == '_')
    {
        return 0;
    }

    return 1;
}

static int consume_keyword(const char **cursor, const char *keyword)
{
    skip_spaces(cursor);
    if (!starts_with_keyword(*cursor, keyword))
    {
        return 0;
    }

    *cursor += strlen(keyword);
    return 1;
}

static int consume_char(const char **cursor, char expected)
{
    skip_spaces(cursor);
    if (**cursor != expected)
    {
        return 0;
    }

    (*cursor)++;
    return 1;
}

static int parse_identifier(const char **cursor, char *buffer, size_t buffer_size)
{
    size_t length = 0;
    const char *start;

    skip_spaces(cursor);
    start = *cursor;

    if (!(isalpha((unsigned char)*start) || *start == '_'))
    {
        return 0;
    }

    while (*start != '\0' && (isalnum((unsigned char)*start) || *start == '_'))
    {
        if (length + 1 >= buffer_size)
        {
            return 0;
        }

        buffer[length++] = *start;
        start++;
    }

    buffer[length] = '\0';
    *cursor = start;
    return 1;
}

static int parse_value_token(const char **cursor, char *buffer, size_t buffer_size)
{
    size_t length = 0;
    const char *p;

    skip_spaces(cursor);
    p = *cursor;

    if (*p == '\'')
    {
        p++;
        while (*p != '\0')
        {
            if (*p == '\'')
            {
                if (p[1] == '\'')
                {
                    if (length + 1 >= buffer_size)
                    {
                        return 0;
                    }

                    buffer[length++] = '\'';
                    p += 2;
                    continue;
                }

                p++;
                break;
            }

            if (length + 1 >= buffer_size)
            {
                return 0;
            }

            buffer[length++] = *p;
            p++;
        }

        if (p == *cursor + 1 || *(p - 1) != '\'')
        {
            return 0;
        }
    }
    else
    {
        char temp[MAX_VALUE_LEN];
        size_t temp_length = 0;

        while (*p != '\0' && *p != ',' && *p != ')' && *p != ';')
        {
            if (temp_length + 1 >= sizeof(temp))
            {
                return 0;
            }

            temp[temp_length++] = *p;
            p++;
        }

        temp[temp_length] = '\0';
        trim_in_place(temp);

        if (temp[0] == '\0')
        {
            return 0;
        }

        if (!copy_with_limit(buffer, buffer_size, temp))
        {
            return 0;
        }

        *cursor = p;
        return 1;
    }

    buffer[length] = '\0';
    *cursor = p;
    return 1;
}

static int parse_identifier_list_in_parentheses(const char **cursor,
                                                char items[MAX_COLUMNS][MAX_IDENTIFIER_LEN],
                                                int *count)
{
    int index = 0;

    if (!consume_char(cursor, '('))
    {
        return 0;
    }

    while (1)
    {
        if (index >= MAX_COLUMNS)
        {
            return 0;
        }

        if (!parse_identifier(cursor, items[index], MAX_IDENTIFIER_LEN))
        {
            return 0;
        }

        index++;
        skip_spaces(cursor);

        if (**cursor == ',')
        {
            (*cursor)++;
            continue;
        }

        if (**cursor == ')')
        {
            (*cursor)++;
            break;
        }

        return 0;
    }

    *count = index;
    return index > 0;
}

static int parse_value_list_in_parentheses(const char **cursor,
                                           char items[MAX_COLUMNS][MAX_VALUE_LEN],
                                           int *count)
{
    int index = 0;

    if (!consume_char(cursor, '('))
    {
        return 0;
    }

    while (1)
    {
        if (index >= MAX_COLUMNS)
        {
            return 0;
        }

        if (!parse_value_token(cursor, items[index], MAX_VALUE_LEN))
        {
            return 0;
        }

        index++;
        skip_spaces(cursor);

        if (**cursor == ',')
        {
            (*cursor)++;
            continue;
        }

        if (**cursor == ')')
        {
            (*cursor)++;
            break;
        }

        return 0;
    }

    *count = index;
    return index > 0;
}

static int parse_select_list(const char **cursor, SelectStatement *stmt)
{
    int count = 0;

    skip_spaces(cursor);
    if (**cursor == '*')
    {
        stmt->select_all = 1;
        (*cursor)++;
        return 1;
    }

    stmt->select_all = 0;

    while (1)
    {
        if (count >= MAX_COLUMNS)
        {
            return 0;
        }

        if (!parse_identifier(cursor, stmt->columns[count], MAX_IDENTIFIER_LEN))
        {
            return 0;
        }

        count++;
        skip_spaces(cursor);

        if (**cursor == ',')
        {
            (*cursor)++;
            continue;
        }

        break;
    }

    stmt->column_count = count;
    return count > 0;
}

static int parse_insert_statement(const char *sql, Statement *statement)
{
    const char *cursor = sql;
    InsertStatement *stmt = &statement->as.insert_stmt;

    if (!consume_keyword(&cursor, "INSERT"))
    {
        return 0;
    }

    if (!consume_keyword(&cursor, "INTO"))
    {
        return 0;
    }

    if (!parse_identifier(&cursor, stmt->table, sizeof(stmt->table)))
    {
        return 0;
    }

    if (!parse_identifier_list_in_parentheses(&cursor, stmt->columns, &stmt->column_count))
    {
        return 0;
    }

    if (!consume_keyword(&cursor, "VALUES"))
    {
        return 0;
    }

    if (!parse_value_list_in_parentheses(&cursor, stmt->values, &stmt->value_count))
    {
        return 0;
    }

    if (stmt->column_count != stmt->value_count)
    {
        return 0;
    }

    skip_spaces(&cursor);
    if (*cursor == ';')
    {
        cursor++;
    }

    skip_spaces(&cursor);
    if (*cursor != '\0')
    {
        return 0;
    }

    statement->type = STMT_INSERT;
    return 1;
}

static int parse_select_statement(const char *sql, Statement *statement)
{
    const char *cursor = sql;
    SelectStatement *stmt = &statement->as.select_stmt;

    stmt->column_count = 0;
    stmt->select_all = 0;

    if (!consume_keyword(&cursor, "SELECT"))
    {
        return 0;
    }

    if (!parse_select_list(&cursor, stmt))
    {
        return 0;
    }

    if (!consume_keyword(&cursor, "FROM"))
    {
        return 0;
    }

    if (!parse_identifier(&cursor, stmt->table, sizeof(stmt->table)))
    {
        return 0;
    }

    skip_spaces(&cursor);
    if (*cursor == ';')
    {
        cursor++;
    }

    skip_spaces(&cursor);
    if (*cursor != '\0')
    {
        return 0;
    }

    statement->type = STMT_SELECT;
    return 1;
}

/* Parse the supported SQL grammar directly into a tagged statement struct. */
int parse_sql(const char *sql, Statement *statement)
{
    if (parse_insert_statement(sql, statement))
    {
        return 1;
    }

    return parse_select_statement(sql, statement);
}
