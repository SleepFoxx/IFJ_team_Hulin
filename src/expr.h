/*
 * Project: Implementation of a compiler for the IFJ26 language
 * File: expr.h
 * Description: Expression parser
 * Author: [Jakub Hulín] (xhulinj00)
 * Date: 09.11.2026
 */
#ifndef EXPR_H
#define EXPR_H

#include "ast.h"
#include "parser.h"

/*
 * Parse expression starting with parser->current_token
 * (NEWLINE, ';', then, do, EOF, ...)
 * Returns 0, ERROR_LEXICAL, ERROR_SYNTAX or ERROR_INTERNAL
 * On success *out owns the AST, on error *out is NULL
 */
int expr_parse(Parser* parser, AstNode** out);
/*
 * Same as expr_parse but the parser took its first token
 * ID called name on line
 * '(' after it = function call (FUNEXP), otherwise variable
 */
int expr_parse_id(Parser* parser, const char* name, int line, AstNode** out);

#endif
