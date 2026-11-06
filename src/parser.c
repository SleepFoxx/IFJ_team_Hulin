/*
 * Project: Implementation of a compiler for the IFJ26 language
 * File: parser.h
 * Description: main recursive descent parser file
 * Author: [Ronnie Rybárik] (xrybarr00)
 * Date: 04.11.2026
 */

#include "parser.h"
#include "error.h"
#include "scanner.h"
#include "token.h"

#include <stdlib.h>
#include <string.h>

/* static helper functions for token handling */

static int token_advance(Parser* p)
{
    token_free(&p->current_token);
    return scanner_next(&p->current_token);
}

static int token_expect(Parser* p, TokenType expected)
{
    if (p->current_token.type == expected) {
        int err = token_advance(p);
        return (err == 0) ? 0 : err;
    }
    return ERROR_SYNTAX;
}

static int eol_expect(Parser* p)
{
    if (p->current_token.type == TOK_NEWLINE || p->current_token.type == TOK_SEMICOLON) {
        return token_advance(p);
    }
    return ERROR_SYNTAX;
}

/* declarations of recursive descent parser functions */

static int parse_func_list(Parser* p, AstNode** out_func_list);
static int parse_func_def(Parser* p, AstNode** out_func_def);
static int parse_param_list(Parser* p, AstNode** out_param_list);
static int parse_type(Parser* p, AstType* out_type);
static int parse_func_body(Parser* p, AstNode** out_func_body);
static int parse_block(Parser* p, AstNode** out_block);
static int parse_stmt(Parser* p, AstNode** out_stmt);
static int parse_expr(Parser* p, AstNode** out_expr);
static int parse_var_def(Parser* p, AstNode** out_var_def);
static int parse_assign_stmt(Parser* p, AstNode** out_assign_stmt);
static int parse_call_expr(Parser* p, AstNode** out_call_expr);
static int parse_if_stmt(Parser* p, AstNode** out_if_stmt);
static int parse_while_stmt(Parser* p, AstNode** out_while_stmt);
static int parse_return_stmt(Parser* p, AstNode** out_return_stmt);
static int parse_expr_or_call(Parser* p, AstNode** out_expr_or_call);
static int parse_arg_list(Parser* p, AstNode** out_arg_list);
static int parse_arg(Parser* p, AstNode** out_arg);

/* <program> -> TOK_KW_IMPORT TOK_ID(ifj26) TOK_DOT TOK_MUL TOK_NEWLINE <func_list> TOK_EOF */
int parse_program(AstNode** out_ast)
{
    Parser p;
    p.current_token.str_value = NULL;

    int err = scanner_next(&p.current_token);
    if (err != 0) {
        return err;
    }

    if ((err = token_expect(&p, TOK_KW_IMPORT)) != 0) {
        return err;
    }

    if (p.current_token.type != TOK_ID || strcmp(p.current_token.str_value, "ifj26") != 0) {
        token_free(&p.current_token);
        return ERROR_SYNTAX;
    }

    if ((err = token_expect(&p, TOK_ID)) != 0) {
        return err;
    }

    if ((err = token_expect(&p, TOK_DOT)) != 0) {
        return err;
    }

    if ((err = token_expect(&p, TOK_MUL)) != 0) {
        return err;
    }

    if ((err = token_expect(&p, TOK_NEWLINE)) != 0) {
        return err;
    }

    AstNode* func_list = NULL;
    if ((err = parse_func_list(&p, &func_list)) != 0) {
        free_ast(func_list);
        return err;
    }

    if (p.current_token.type != TOK_EOF) {
        free_ast(func_list);
        token_free(&p.current_token);
        return ERROR_SYNTAX;
    }

    *out_ast = create_program_node(func_list, 1);
    token_free(&p.current_token);
    return 0;
}