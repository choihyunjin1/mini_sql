#ifndef PARSER_H
#define PARSER_H

#include "statement.h"

int parse_sql(const char *sql, Statement *statement);

#endif
