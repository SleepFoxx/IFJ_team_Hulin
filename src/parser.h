/*
 * Project: Implementation of a compiler for the IFJ26 language
 * File: parser.h
 * Description: header file for syntax analyzer
 * Author: [Ronnie Rybárik] (xrybarr00)
 * Date: 04.11.2026
 */

#ifndef PARSER_H
#define PARSER_H

#include "ast.h"
#include "token.h"

typedef struct {
    Token current_token;
    TokenType last_consumed;
} Parser;

int parse_program(AstNode** out_ast);

int parse_if_expr(Parser* parser, AstNode** out_if);

#endif