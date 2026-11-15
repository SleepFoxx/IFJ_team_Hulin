/*
 * Project: Implementation of a compiler for the IFJ26 language
 * File: parser.c
 * Description: main recursive descent parser file
 * Author: [Ronnie Rybárik] (xrybarr00)
 * Date: 04.11.2026
 * AI: Prompt: "skontroluj tento parser napisany rekurzivnym zostupom podla mojej LL gramatiky, najdi chyby, memory leaky a ak su tak nesulady s mojou gramatikou a specifikaciou, kod za mna nepis, len mi povedz co je zle a preco, navrhni zmeny a vylepsenia"
 *     Model: Claude Sonnet 5.5 medium effort
 */

#include "parser.h"
#include "ast.h"
#include "error.h"
#include "expr.h"
#include "scanner.h"
#include "token.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char* mem_string(const char* str)
{
    size_t len = strlen(str) + 1;
    char* copy = malloc(len);
    if (!copy) {
        fprintf(stderr, "Internal error: Memory allocation failed for string copy.\n");
        return NULL;
    }
    memcpy(copy, str, len);
    return copy;
}

static int current_line(Parser* p)
{
    return p->current_token.line;
}

/* appends node to the end of a linked list */
static void list_push(AstNode** head, AstNode** tail, AstNode* node)
{
    if (*head == NULL) {
        *head = node;
        *tail = node;
    } else {
        (*tail)->next = node;
        *tail = node;
    }
}

/* static helper functions for token handling */

/* frees the current token and loads the next one */
static int token_advance(Parser* p)
{
    token_free(&p->current_token);
    return scanner_next(&p->current_token);
}

/* checks that the current token has the expected type and consumes it */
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

static int parse_block(Parser* p, AstNode** out_block);
static int parse_stmt(Parser* p, AstNode** out_stmt);
static int parse_var_def(Parser* p, AstNode** out_var_def);
static int parse_return_stmt(Parser* p, AstNode** out_return_stmt);
static int parse_if_stmt(Parser* p, AstNode** out_if_stmt);
static int parse_while_stmt(Parser* p, AstNode** out_while_stmt);
static int parse_id_stmt(Parser* p, AstNode** out_id_stmt);
static int parse_expr_or_call(Parser* p, AstNode** out_expr_or_call);
static int parse_call_or_rest(Parser* p, const char* name, int line, AstNode** out_call_or_rest);
static int parse_arg_list(Parser* p, AstNode** out_arg_list);
static int parse_arg(Parser* p, AstNode** out_arg);
static int parse_func_list(Parser* p, AstNode** out_func_list);
static int parse_func_def(Parser* p, AstNode** out_func_def);
static int parse_param_list(Parser* p, AstNode** out_param_list);
static int parse_type(Parser* p, AstType* out_type);
static int parse_func_body(Parser* p, AstNode** out_func_body);

/* <program> -> TOK_KW_IMPORT TOK_ID(ifj26) TOK_DOT TOK_MUL TOK_NEWLINE <func_list> TOK_EOF */
int parse_program(AstNode** out_ast)
{
    Parser p;
    memset(&p, 0, sizeof(p));
    *out_ast = NULL;

    int err = scanner_next(&p.current_token); // initialize the first token
    if (err != 0) {
        token_free(&p.current_token);
        return err;
    }

    if ((err = token_expect(&p, TOK_KW_IMPORT)) != 0) {
        token_free(&p.current_token);
        return err;
    }

    if (p.current_token.type != TOK_ID || strcmp(p.current_token.str_value, "ifj26") != 0) {
        token_free(&p.current_token);
        return ERROR_SYNTAX;
    }

    if ((err = token_expect(&p, TOK_ID)) != 0) {
        token_free(&p.current_token);
        return err;
    }

    if ((err = token_expect(&p, TOK_DOT)) != 0) {
        token_free(&p.current_token);
        return err;
    }

    if ((err = token_expect(&p, TOK_MUL)) != 0) {
        token_free(&p.current_token);
        return err;
    }

    if ((err = token_expect(&p, TOK_NEWLINE)) != 0) {
        token_free(&p.current_token);
        return err;
    }

    AstNode* func_list = NULL;
    if ((err = parse_func_list(&p, &func_list)) != 0) {
        free_ast(func_list);
        token_free(&p.current_token);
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

/* <func_list> -> <func_def> <func_list> */
/* <func_list> -> ε */
static int parse_func_list(Parser* p, AstNode** out_func_list)
{
    AstNode* head = NULL;
    AstNode* tail = NULL;
    *out_func_list = NULL;

    while (p->current_token.type == TOK_KW_DEF || p->current_token.type == TOK_AT_MAIN) {
        AstNode* func_def = NULL;
        int err = parse_func_def(p, &func_def);
        if (err != 0) {
            free_ast(func_def);
            free_ast(head);
            return err;
        }
        list_push(&head, &tail, func_def);
    }

    *out_func_list = head;
    return 0;
}

/* <func_def> -> <main_annot> TOK_KW_DEF TOK_ID TOK_LPAR <param_list> TOK_RPAR <ret_type> TOK_ASSIGN <func_body> */
static int parse_func_def(Parser* p, AstNode** out_func_def)
{
    int err;
    int line = current_line(p);
    bool is_main = false;
    AstType return_type = AST_TYPE_UNKNOWN;
    char* func_name = NULL;
    AstNode* param_list = NULL;
    AstNode* block = NULL;

    /* <main_annot> -> TOK_AT_MAIN <opt_newline> */
    /* <main_annot> -> ε */
    if (p->current_token.type == TOK_AT_MAIN) {
        is_main = true;
        err = token_advance(p);

        if (err != 0) {
            return err;
        }

        if (p->current_token.type == TOK_NEWLINE) {
            err = token_advance(p);
            if (err != 0) {
                return err;
            }
        }
    }

    err = token_expect(p, TOK_KW_DEF);
    if (err != 0) {
        return err;
    }

    if (p->current_token.type != TOK_ID) {
        return ERROR_SYNTAX;
    }

    func_name = mem_string(p->current_token.str_value);
    if (func_name == NULL) {
        return ERROR_INTERNAL;
    }

    err = token_advance(p);
    if (err != 0) {
        free(func_name);
        return err;
    }

    err = token_expect(p, TOK_LPAR);
    if (err != 0) {
        free(func_name);
        return err;
    }

    err = parse_param_list(p, &param_list);
    if (err != 0) {
        free(func_name);
        free_ast(param_list);
        return err;
    }

    err = token_expect(p, TOK_RPAR);
    if (err != 0) {
        free(func_name);
        free_ast(param_list);
        return err;
    }

    /* <ret_type> -> TOK_COLON <type> */
    /* <ret_type> -> ε */
    if (p->current_token.type == TOK_COLON) {
        err = token_advance(p);
        if (err != 0) {
            free(func_name);
            free_ast(param_list);
            return err;
        }

        err = parse_type(p, &return_type);
        if (err != 0) {
            free(func_name);
            free_ast(param_list);
            return err;
        }
    }

    err = token_expect(p, TOK_ASSIGN);
    if (err != 0) {
        free(func_name);
        free_ast(param_list);
        return err;
    }

    err = parse_func_body(p, &block);
    if (err != 0) {
        free(func_name);
        free_ast(param_list);
        free_ast(block);
        return err;
    }

    *out_func_def = create_func_node(func_name, param_list, return_type, is_main, block, line);
    free(func_name);

    return 0;
}

/* <param_list> -> TOK_ID TOK_COLON <type> <param_tail> */
/* <param_list> -> ε */
static int parse_param_list(Parser* p, AstNode** out_param_list)
{
    AstNode* head = NULL;
    AstNode* tail = NULL;
    *out_param_list = NULL;
    int err;

    while (p->current_token.type == TOK_ID) {
        int line = current_line(p);
        char* param_name = mem_string(p->current_token.str_value);
        AstType type;

        if (param_name == NULL) {
            free_ast(head);
            return ERROR_INTERNAL;
        }

        err = token_advance(p); // consume TOK_ID
        if (err != 0) {
            free(param_name);
            free_ast(head);
            return err;
        }

        err = token_expect(p, TOK_COLON);
        if (err != 0) {
            free(param_name);
            free_ast(head);
            return err;
        }

        err = parse_type(p, &type);
        if (err != 0) {
            free(param_name);
            free_ast(head);
            return err;
        }

        list_push(&head, &tail, create_param_node(param_name, type, line));
        free(param_name);

        /* <param_tail> -> TOK_COMMA <param_after_comma> */
        /* <param_tail> -> ε */
        if (p->current_token.type != TOK_COMMA) {
            break;
        }

        int comma_line = current_line(p);
        err = token_advance(p); // consume TOK_COMMA
        if (err != 0) {
            free_ast(head);
            return err;
        }

        if (p->current_token.type == TOK_RPAR) {
            if (current_line(p) <= comma_line) {
                free_ast(head);
                return ERROR_SYNTAX;
            }
            break; // allow trailing comma before closing )
        }
    }

    *out_param_list = head;
    return 0;
}

/* <type> -> TOK_KW_INT */
/* <type> -> TOK_KW_DOUBLE */
/* <type> -> TOK_KW_STRING */
/* <type> -> TOK_KW_UNIT  */
/* <type> -> TOK_KW_BOOLEAN */
static int parse_type(Parser* p, AstType* out_type)
{
    switch (p->current_token.type) {
    case TOK_KW_INT:
        *out_type = AST_TYPE_INT;
        break;
    case TOK_KW_DOUBLE:
        *out_type = AST_TYPE_DOUBLE;
        break;
    case TOK_KW_STRING:
        *out_type = AST_TYPE_STRING;
        break;
    case TOK_KW_UNIT:
        *out_type = AST_TYPE_UNIT;
        break;
    case TOK_KW_BOOLEAN:
        *out_type = AST_TYPE_BOOL;
        break;
    default:
        return ERROR_SYNTAX;
    }
    return token_advance(p);
}

/* <func_body> -> <block> */
/* <func_body> -> <expr_or_call> TOK_NEWLINE */
static int parse_func_body(Parser* p, AstNode** out_func_body)
{
    int err;
    int line = current_line(p);

    if (p->current_token.type == TOK_NEWLINE) {
        return parse_block(p, out_func_body);
    }

    AstNode* expr_or_call = NULL;

    err = parse_expr_or_call(p, &expr_or_call);
    if (err != 0) {
        free_ast(expr_or_call);
        return err;
    }

    err = token_expect(p, TOK_NEWLINE);
    if (err != 0) {
        free_ast(expr_or_call);
        return err;
    }

    *out_func_body = create_block_node(expr_or_call, line);
    return 0;
}

/* <block> -> TOK_NEWLINE TOK_INDENT <block_stmts> TOK_DEDENT */
static int parse_block(Parser* p, AstNode** out_block)
{
    int err;
    int line = current_line(p);
    AstNode* head = NULL;
    AstNode* tail = NULL;

    err = token_expect(p, TOK_NEWLINE);
    if (err != 0) {
        return err;
    }

    err = token_expect(p, TOK_INDENT);
    if (err != 0) {
        return err;
    }

    /* <block_stmts> -> <stmt> <more_stmts>: atleast one statement, block cannot be empty */
    do {
        AstNode* stmt = NULL;

        err = parse_stmt(p, &stmt);
        if (err != 0) {
            free_ast(stmt);
            free_ast(head);
            return err;
        }
        list_push(&head, &tail, stmt);
    } while (p->current_token.type != TOK_DEDENT && p->current_token.type != TOK_EOF);

    err = token_expect(p, TOK_DEDENT);
    if (err != 0) {
        free_ast(head);
        return err;
    }

    *out_block = create_block_node(head, line);
    return 0;
}

/* <stmt> -> <var_def> */
/* <stmt> -> <return_stmt> */
/* <stmt> -> <if_stmt> */
/* <stmt> -> <while_stmt> */
/* <stmt> -> <id_stmt> */
/* <stmt> -> <expr_nonid> <eol> */
static int parse_stmt(Parser* p, AstNode** out_stmt)
{
    switch (p->current_token.type) {
    case TOK_KW_VAL:
    case TOK_KW_VAR:
        return parse_var_def(p, out_stmt);
    case TOK_KW_RETURN:
        return parse_return_stmt(p, out_stmt);
    case TOK_KW_IF:
        return parse_if_stmt(p, out_stmt);
    case TOK_KW_WHILE:
        return parse_while_stmt(p, out_stmt);
    case TOK_ID:
        return parse_id_stmt(p, out_stmt);
    default: {
        AstNode* expr_nonid = NULL;
        int err = expr_parse(p, &expr_nonid);
        if (err != 0) {
            free_ast(expr_nonid);
            return err;
        }

        err = eol_expect(p);
        if (err != 0) {
            free_ast(expr_nonid);
            return err;
        }

        *out_stmt = expr_nonid;
        return 0;
    }
    }
}

/* <var_def> -> <mutability> TOK_ID <opt_type> TOK_ASSIGN <expr_or_call> <eol> */
static int parse_var_def(Parser* p, AstNode** out_var_def)
{
    int err;
    int line = current_line(p);
    bool is_mutable;
    if (p->current_token.type == TOK_KW_VAR) {
        is_mutable = true;
    } else if (p->current_token.type == TOK_KW_VAL) {
        is_mutable = false;
    } else {
        return ERROR_SYNTAX;
    }
    AstType declared_type = AST_TYPE_UNKNOWN;
    char* var_name = NULL;
    AstNode* initial_value = NULL;

    err = token_advance(p); // consume TOK_KW_VAR or TOK_KW_VAL
    if (err != 0) {
        return err;
    }

    if (p->current_token.type != TOK_ID) {
        return ERROR_SYNTAX;
    }
    var_name = mem_string(p->current_token.str_value);

    if (var_name == NULL) {
        return ERROR_INTERNAL;
    }

    err = token_advance(p);
    if (err != 0) {
        free(var_name);
        return err;
    }
    /* <opt_type> -> TOK_COLON <type> */
    /* <opt_type> -> ε */
    if (p->current_token.type == TOK_COLON) {
        err = token_advance(p);
        if (err != 0) {
            free(var_name);
            return err;
        }
        err = parse_type(p, &declared_type);
        if (err != 0) {
            free(var_name);
            return err;
        }
    }

    err = token_expect(p, TOK_ASSIGN);
    if (err != 0) {
        free(var_name);
        return err;
    }

    err = parse_expr_or_call(p, &initial_value);
    if (err != 0) {
        free(var_name);
        free_ast(initial_value);
        return err;
    }

    err = eol_expect(p);
    if (err != 0) {
        free(var_name);
        free_ast(initial_value);
        return err;
    }

    *out_var_def = create_var_def_node(var_name, is_mutable, declared_type, initial_value, line);
    free(var_name);
    return 0;
}

/* <return_stmt> -> TOK_KW_RETURN <return_val> <eol> */
static int parse_return_stmt(Parser* p, AstNode** out_return_stmt)
{
    int err;
    int line = current_line(p);
    AstNode* return_value = NULL;

    err = token_advance(p); // consume TOK_KW_RETURN
    if (err != 0) {
        return err;
    }

    if (p->current_token.type != TOK_NEWLINE && p->current_token.type != TOK_SEMICOLON) {
        err = parse_expr_or_call(p, &return_value);
        if (err != 0) {
            free_ast(return_value);
            return err;
        }
    }

    err = eol_expect(p);
    if (err != 0) {
        free_ast(return_value);
        return err;
    }

    *out_return_stmt = create_return_node(return_value, line);
    return 0;
}

/* <if_stmt> -> TOK_KW_IF <expr> TOK_KW_THEN <block> <else_part> */
static int parse_if_stmt(Parser* p, AstNode** out_if_stmt)
{
    int err;
    int line = current_line(p);
    AstNode* condition = NULL;
    AstNode* then_branch = NULL;
    AstNode* else_branch = NULL;

    err = token_advance(p); // consume TOK_KW_IF
    if (err != 0) {
        return err;
    }

    err = expr_parse(p, &condition);
    if (err != 0) {
        free_ast(condition);
        return err;
    }

    err = token_expect(p, TOK_KW_THEN);
    if (err != 0) {
        free_ast(condition);
        return err;
    }

    err = parse_block(p, &then_branch);
    if (err != 0) {
        free_ast(condition);
        free_ast(then_branch);
        return err;
    }

    /* <else_part> -> TOK_KW_ELSE <else_body> */
    /* <else_part> -> ε */
    if (p->current_token.type == TOK_KW_ELSE) {
        err = token_advance(p); // consume TOK_KW_ELSE
        if (err != 0) {
            free_ast(condition);
            free_ast(then_branch);
            return err;
        }

        /* <else_body> -> <if_stmt> */
        /* <else_body> -> <block> */
        if (p->current_token.type == TOK_KW_IF) { /* else if */
            int else_line = current_line(p);
            AstNode* nested_if = NULL;

            err = parse_if_stmt(p, &nested_if);
            if (err != 0) {
                free_ast(condition);
                free_ast(then_branch);
                free_ast(nested_if);
                return err;
            }
            else_branch = create_block_node(nested_if, else_line);
        } else {
            err = parse_block(p, &else_branch);
            if (err != 0) {
                free_ast(condition);
                free_ast(then_branch);
                free_ast(else_branch);
                return err;
            }
        }
    }

    *out_if_stmt = create_if_node(condition, then_branch, else_branch, line);
    return 0;
}

/* <while_stmt> -> TOK_KW_WHILE <expr> TOK_KW_DO <block> */
static int parse_while_stmt(Parser* p, AstNode** out_while_stmt)
{
    int err;
    int line = current_line(p);
    AstNode* condition = NULL;
    AstNode* body = NULL;

    err = token_advance(p); // consume TOK_KW_WHILE
    if (err != 0) {
        return err;
    }

    err = expr_parse(p, &condition);
    if (err != 0) {
        free_ast(condition);
        return err;
    }

    err = token_expect(p, TOK_KW_DO);
    if (err != 0) {
        free_ast(condition);
        return err;
    }

    err = parse_block(p, &body);
    if (err != 0) {
        free_ast(condition);
        free_ast(body);
        return err;
    }

    *out_while_stmt = create_while_node(condition, body, line);
    return 0;
}

/* <id_stmt> -> TOK_ID <id_tail> */
/* <id_tail> -> TOK_ASSIGN <expr_or_call> <eol> */
/* <id_tail> -> <call_or_rest> <eol> */
static int parse_id_stmt(Parser* p, AstNode** out_id_stmt)
{
    int err;
    int line = current_line(p);
    char* id_name = mem_string(p->current_token.str_value);
    AstNode* node = NULL;

    if (id_name == NULL) {
        return ERROR_INTERNAL;
    }

    err = token_advance(p); // consume TOK_ID
    if (err != 0) {
        free(id_name);
        return err;
    }

    if (p->current_token.type == TOK_ASSIGN) {
        err = token_advance(p);
        if (err != 0) {
            free(id_name);
            return err;
        }
        AstNode* value = NULL;
        err = parse_expr_or_call(p, &value);
        if (err != 0) {
            free(id_name);
            free_ast(value);
            return err;
        }
        node = create_assign_node(id_name, value, line);
    } else {
        err = parse_call_or_rest(p, id_name, line, &node);
        if (err != 0) {
            free(id_name);
            free_ast(node);
            return err;
        }
    }

    err = eol_expect(p);
    if (err != 0) {
        free(id_name);
        free_ast(node);
        return err;
    }

    free(id_name);
    *out_id_stmt = node;
    return 0;
}

/* <expr_or_call> -> TOK_ID <call_or_rest> */
/* <expr_or_call> -> <expr_nonid> */
static int parse_expr_or_call(Parser* p, AstNode** out_expr_or_call)
{
    if (p->current_token.type != TOK_ID) {
        return expr_parse(p, out_expr_or_call);
    }

    int err;
    int line = current_line(p);
    char* name = mem_string(p->current_token.str_value);

    if (name == NULL) {
        return ERROR_INTERNAL;
    }

    err = token_advance(p); // consume TOK_ID
    if (err != 0) {
        free(name);
        return err;
    }

    if (err == 0) {
        err = parse_call_or_rest(p, name, line, out_expr_or_call);
    }

    free(name);
    return err;
}

/* <call_or_rest> -> TOK_LPAR <arg_list> TOK_RPAR */
/* <call_or_rest> -> <expr_rest> */
static int parse_call_or_rest(Parser* p, const char* name, int line, AstNode** out_call_or_rest)
{
    int err;

    if (name == NULL) {
        return ERROR_INTERNAL;
    }

    if (p->current_token.type == TOK_LPAR) {
        AstNode* arg_list = NULL;
        err = token_advance(p); // consume TOK_LPAR
        if (err != 0) {
            free_ast(arg_list);
            return err;
        }
        err = parse_arg_list(p, &arg_list);
        if (err != 0) {
            free_ast(arg_list);
            return err;
        }
        err = token_expect(p, TOK_RPAR);
        if (err != 0) {
            free_ast(arg_list);
            return err;
        }

        *out_call_or_rest = create_call_node(name, arg_list, line);
        return 0;
    }

    /* <expr_rest>: (with ε) , precedence parser takes over */
    AstNode* var_node = create_var_node(name, line);
    return expr_parse_rest(p, var_node, out_call_or_rest);
}

/* <arg_list> -> <arg> <arg_tail> */
/* <arg_list> -> ε */
static int parse_arg_list(Parser* p, AstNode** out_arg_list)
{
    int err;
    AstNode* head = NULL;
    AstNode* tail = NULL;

    while (p->current_token.type != TOK_RPAR) {
        AstNode* arg = NULL;
        err = parse_arg(p, &arg);
        if (err != 0) {
            free_ast(arg);
            free_ast(head);
            return err;
        }
        list_push(&head, &tail, arg);

        if (p->current_token.type != TOK_COMMA) {
            break;
        }

        int comma_line = current_line(p);
        err = token_advance(p); // consume TOK_COMMA
        if (err != 0) {
            free_ast(head);
            return err;
        }

        if (p->current_token.type == TOK_RPAR) {
            if (current_line(p) <= comma_line) {
                free_ast(head);
                return ERROR_SYNTAX;
            }
            break; // allow trailing comma before closing )
        }
    }

    *out_arg_list = head;
    return 0;
}

/* <arg> -> TOK_ID */
/* <arg> -> TOK_INT */
/* <arg> -> TOK_DOUBLE */
/* <arg> -> TOK_STRING */
/* <arg> -> TOK_LPAR TOK_RPAR */
/* <arg> -> TOK_KW_TRUE */
/* <arg> -> TOK_KW_FALSE */
static int parse_arg(Parser* p, AstNode** out_arg)
{
    int err;
    int line = current_line(p);

    switch (p->current_token.type) {
    case TOK_ID:
        *out_arg = create_var_node(p->current_token.str_value, line);
        break;
    case TOK_INT:
        *out_arg = create_int_lit_node(p->current_token.int_value, line);
        break;
    case TOK_DOUBLE:
        *out_arg = create_double_lit_node(p->current_token.double_value, line);
        break;
    case TOK_STRING:
        *out_arg = create_string_lit_node(p->current_token.str_value, line);
        break;
    case TOK_LPAR:
        err = token_advance(p); // consume TOK_LPAR
        if (err != 0) {
            return err;
        }
        if (p->current_token.type != TOK_RPAR) {
            return ERROR_SYNTAX;
        }
        *out_arg = create_unit_lit_node(line);
        break;
    case TOK_KW_TRUE:
        *out_arg = create_bool_lit_node(true, line);
        break;
    case TOK_KW_FALSE:
        *out_arg = create_bool_lit_node(false, line);
        break;

    default:
        return ERROR_SYNTAX;
    }

    err = token_advance(p);
    if (err != 0) {
        free_ast(*out_arg);
        *out_arg = NULL;
        return err;
    }
    return 0;
}
