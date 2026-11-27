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

/* returns a heap copy of str */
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

/* line number of the current token */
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
    p->last_consumed = p->current_token.type;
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

/* consumes a mandatory statement terminator */
static int eol_expect(Parser* p)
{
    if (p->current_token.type == TOK_NEWLINE || p->current_token.type == TOK_SEMICOLON) {
        return token_advance(p);
    }
    return ERROR_SYNTAX;
}

/*  ends a statement that may have finished with an indented block */
/* if the last consumed token was DEDENT the block already terminated the statement and no newline/semicolon is required */
static int stmt_end(Parser* p)
{
    if (p->last_consumed == TOK_DEDENT) {
        return 0;
    }
    return eol_expect(p);
}

/* compares token string value to a "word" */
static bool is_word(const Parser* p, const char* word)
{
    return p->current_token.type == TOK_ID && strcmp(p->current_token.str_value, word) == 0;
}

static int parse_block(Parser* p, AstNode** out_block);
static int parse_stmt(Parser* p, AstNode** out_stmt);
static int parse_var_def(Parser* p, AstNode** out_var_def);
static int parse_return_stmt(Parser* p, AstNode** out_return_stmt);
static int parse_if(Parser* p, bool is_expr, AstNode** out_if);
static int parse_branch(Parser* p, AstNode** out_branch);
static int parse_inline_stmt(Parser* p, AstNode** out_inline_stmt);
static int parse_for(Parser* p, AstNode** out_for);
static int parse_while_stmt(Parser* p, AstNode** out_while_stmt);
static int parse_id_stmt(Parser* p, AstNode** out_id_stmt);
static int parse_expr_or_call(Parser* p, AstNode** out_expr_or_call);
static int parse_call_or_rest(Parser* p, const char* name, int line, AstNode** out_call_or_rest);
static int parse_func_list(Parser* p, AstNode** out_func_list);
static int parse_extension(Parser* p, AstNode** out_first, AstNode** out_last);
static int parse_func_def(Parser* p, const char* recv_name, AstType recv_type, AstNode** out_func_def);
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
/* <func_list> -> <extension_def> <func_list> */
/* <func_list> -> ε */
static int parse_func_list(Parser* p, AstNode** out_func_list)
{
    AstNode* head = NULL;
    AstNode* tail = NULL;
    *out_func_list = NULL;

    while (p->current_token.type == TOK_KW_DEF || p->current_token.type == TOK_AT_MAIN || p->current_token.type == TOK_KW_EXTENSION) {
        int err;

        if (p->current_token.type == TOK_KW_EXTENSION) {
            AstNode* ext_first = NULL;
            AstNode* ext_last = NULL;

            err = parse_extension(p, &ext_first, &ext_last);
            if (err != 0) {
                free_ast(head);
                return err;
            }

            if (head == NULL) {
                head = ext_first;
            } else {
                tail->next = ext_first;
            }
            tail = ext_last;
            continue;
        }

        AstNode* func_def = NULL;
        err = parse_func_def(p, NULL, AST_TYPE_UNKNOWN, &func_def);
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

/* <func_def> -> <main_annot> <def_rest> */
/* <def_rest> -> TOK_KW_DEF TOK_ID <param_lists> <ret_type> TOK_ASSIGN <func_body> */
static int parse_func_def(Parser* p, const char* recv_name, AstType recv_type, AstNode** out_func_def)
{
    int err;
    int line = current_line(p);
    bool is_main = false;
    AstType return_type = AST_TYPE_UNKNOWN;
    char* func_name = NULL;
    AstNode* param_list = NULL;
    AstNode* param_tail = NULL;
    int param_list_count = 0;
    int* param_list_sizes = NULL;
    AstNode* block = NULL;

    /* <main_annot> -> TOK_AT_MAIN <opt_newline> */
    /* <main_annot> -> ε */
    if (p->current_token.type == TOK_AT_MAIN) {
        is_main = true;
        err = token_advance(p);

        /* <opt_newline> -> TOK_NEWLINE */
        /* <opt_newline> -> ε */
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

    /* extension method */
    if (recv_name != NULL) {
        param_list = create_param_node(recv_name, recv_type, line);
        if (param_list == NULL) {
            free(func_name);
            return ERROR_INTERNAL;
        }
        param_tail = param_list;
    }

    /* <param_lists> -> TOK_LPAR <param_list> TOK_RPAR <param_lists> */
    /* <param_lists> -> ε */
    while (p->current_token.type == TOK_LPAR) {
        err = token_advance(p); // consume TOK_LPAR
        if (err != 0) {
            free(func_name);
            free(param_list_sizes);
            free_ast(param_list);
            return err;
        }

        AstNode* current_params = NULL;
        err = parse_param_list(p, &current_params);
        if (err != 0) {
            free(func_name);
            free(param_list_sizes);
            free_ast(param_list);
            free_ast(current_params);
            return err;
        }

        err = token_expect(p, TOK_RPAR);
        if (err != 0) {
            free(func_name);
            free(param_list_sizes);
            free_ast(param_list);
            free_ast(current_params);
            return err;
        }

        int count = 0;
        for (AstNode* node = current_params; node != NULL; node = node->next) {
            count++;
        }

        if (current_params != NULL) {
            if (param_list == NULL) {
                param_list = current_params;
            } else {
                param_tail->next = current_params;
            }

            AstNode* last = current_params;
            while (last->next != NULL) {
                last = last->next;
            }
            param_tail = last;
        }

        int* new_sizes = realloc(param_list_sizes, (param_list_count + 1) * sizeof(int));
        if (new_sizes == NULL) {
            free(func_name);
            free(param_list_sizes);
            free_ast(param_list);
            return ERROR_INTERNAL;
        }

        param_list_sizes = new_sizes;
        param_list_sizes[param_list_count++] = count;
    }

    /* <ret_type> -> TOK_COLON <type> */
    /* <ret_type> -> ε */
    if (p->current_token.type == TOK_COLON) {
        err = token_advance(p);
        if (err != 0) {
            free(func_name);
            free(param_list_sizes);
            free_ast(param_list);
            return err;
        }

        err = parse_type(p, &return_type);
        if (err != 0) {
            free(func_name);
            free(param_list_sizes);
            free_ast(param_list);
            return err;
        }
    }

    err = token_expect(p, TOK_ASSIGN);
    if (err != 0) {
        free(func_name);
        free(param_list_sizes);
        free_ast(param_list);
        return err;
    }

    err = parse_func_body(p, &block);
    if (err != 0) {
        free(func_name);
        free(param_list_sizes);
        free_ast(param_list);
        free_ast(block);
        return err;
    }

    AstNode* func_node = create_func_node(func_name, param_list, return_type, is_main, block, line);
    ast_set_func_param_lists(func_node, param_list_count, param_list_sizes);

    if (recv_name != NULL) {
        ast_set_func_receiver(func_node, recv_name, recv_type);
    }

    *out_func_def = func_node;
    free(func_name);
    free(param_list_sizes);

    return 0;
}

/* <extension_def> -> TOK_KW_EXTENSION TOK_LPAR TOK_ID TOK_COLON <type> TOK_RPAR TOK_NEWLINE TOK_INDENT <ext_funcs> TOK_DEDENT */
/* <ext_funcs> -> <def_rest> <ext_funcs_tail> */
/* <ext_funcs_tail> -> <def_rest> <ext_funcs_tail> */
/* <ext_funcs_tail> -> ε */
static int parse_extension(Parser* p, AstNode** out_first, AstNode** out_last)
{
    int err;
    char* recv_name = NULL;
    AstType recv_type = AST_TYPE_UNKNOWN;
    AstNode* head = NULL;
    AstNode* tail = NULL;

    *out_first = NULL;
    *out_last = NULL;

    err = token_advance(p); // consume TOK_KW_EXTENSION
    if (err != 0) {
        return err;
    }

    err = token_expect(p, TOK_LPAR);
    if (err != 0) {
        return err;
    }

    if (p->current_token.type != TOK_ID) {
        return ERROR_SYNTAX;
    }

    recv_name = mem_string(p->current_token.str_value);
    if (recv_name == NULL) {
        return ERROR_INTERNAL;
    }

    err = token_advance(p); // consume recv name
    if (err == 0) {
        err = token_expect(p, TOK_COLON);
    }

    if (err == 0) {
        err = parse_type(p, &recv_type);
    }

    if (err == 0) {
        err = token_expect(p, TOK_RPAR);
    }

    if (err == 0) {
        err = token_expect(p, TOK_NEWLINE);
    }

    if (err == 0) {
        err = token_expect(p, TOK_INDENT);
    }

    /* atleast 1 method */
    if (err == 0) {
        do {
            AstNode* method = NULL;

            if (p->current_token.type != TOK_KW_DEF) {
                err = ERROR_SYNTAX;
                break;
            }

            err = parse_func_def(p, recv_name, recv_type, &method);
            if (err != 0) {
                free_ast(method);
                break;
            }

            list_push(&head, &tail, method);
        } while (p->current_token.type != TOK_DEDENT && p->current_token.type != TOK_EOF);
    }

    if (err == 0) {
        err = token_expect(p, TOK_DEDENT);
    }

    free(recv_name);

    if (err != 0) {
        free_ast(head);
        return err;
    }

    *out_first = head;
    *out_last = tail;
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

        /* <param_after_comma> -> TOK_ID TOK_COLON <type> <param_tail> */
        /* <param_after_comma> -> ε */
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
/* <func_body> -> <expr_or_call> <stmt_end> */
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

    if (p->last_consumed != TOK_DEDENT) {
        err = token_expect(p, TOK_NEWLINE);
        if (err != 0) {
            free_ast(expr_or_call);
            return err;
        }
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
/* <stmt> -> <return_stmt> <stmt_end> */
/* <stmt> -> <if_stmt> <stmt_end>*/
/* <stmt> -> <while_stmt> */
/* <stmt> -> <id_stmt> <stmt_end> */
/* <stmt> -> <expr_nonid> <stmt_end> */
/* <stmt> -> <for_stmt> <stmt_end> */
static int parse_stmt(Parser* p, AstNode** out_stmt)
{
    AstNode* node = NULL;
    bool may_end_with_block = true;
    int err;

    switch (p->current_token.type) {
    case TOK_KW_VAL:
    case TOK_KW_VAR:
        return parse_var_def(p, out_stmt);
    case TOK_KW_RETURN:
        err = parse_return_stmt(p, &node);
        break;
    case TOK_KW_IF:
        err = parse_if(p, false, &node);
        break;
    case TOK_KW_WHILE:
        return parse_while_stmt(p, out_stmt);
    case TOK_ID:
        if (is_word(p, "for")) {
            err = parse_for(p, &node);
        } else {
            err = parse_id_stmt(p, &node);
        }
        break;
    default: {
        may_end_with_block = false;
        err = expr_parse(p, &node);
        break;
    }
    }

    if (err != 0) {
        free_ast(node);
        return err;
    }

    err = may_end_with_block ? stmt_end(p) : eol_expect(p);
    if (err != 0) {
        free_ast(node);
        return err;
    }

    *out_stmt = node;
    return 0;
}

/* <var_def> -> <mutability> TOK_ID <opt_type> TOK_ASSIGN <expr_or_call> <stmt_end> */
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

    err = stmt_end(p);
    if (err != 0) {
        free(var_name);
        free_ast(initial_value);
        return err;
    }

    *out_var_def = create_var_def_node(var_name, is_mutable, declared_type, initial_value, line);
    free(var_name);
    return 0;
}

/* <return_stmt> -> TOK_KW_RETURN <return_val> */
/* <return_val> -> <expr_or_call> */
/* <return_val> -> ε */
static int parse_return_stmt(Parser* p, AstNode** out_return_stmt)
{
    int err;
    int line = current_line(p);
    AstNode* return_value = NULL;

    err = token_advance(p); // consume TOK_KW_RETURN
    if (err != 0) {
        return err;
    }

    if (p->current_token.type != TOK_NEWLINE && p->current_token.type != TOK_SEMICOLON && p->current_token.type != TOK_KW_ELSE) {
        err = parse_expr_or_call(p, &return_value);
        if (err != 0) {
            free_ast(return_value);
            return err;
        }
    }

    *out_return_stmt = create_return_node(return_value, line);
    return 0;
}

/* <branch> -> <block> */
/* <branch> -> <inline_stmt> */
static int parse_branch(Parser* p, AstNode** out_branch)
{
    if (p->current_token.type == TOK_NEWLINE) {
        return parse_block(p, out_branch);
    }

    int line = current_line(p);
    AstNode* stmt = NULL;

    int err = parse_inline_stmt(p, &stmt);
    if (err != 0) {
        free_ast(stmt);
        return err;
    }

    *out_branch = create_block_node(stmt, line);
    return 0;
}

/* <inline_stmt> -> <return_stmt> */
/* <inline_stmt> -> <id_stmt> */
/* <inline_stmt> -> <expr_nonid> */
/* <inline_stmt> -> <if_stmt> */
static int parse_inline_stmt(Parser* p, AstNode** out_inline_stmt)
{
    switch (p->current_token.type) {
    case TOK_KW_RETURN:
        return parse_return_stmt(p, out_inline_stmt);
    case TOK_ID:
        return parse_id_stmt(p, out_inline_stmt);
    default:
        return parse_expr_or_call(p, out_inline_stmt);
    }
}

/* looks past a newline for else belonging to an inline branch */
static int skip_newline_before_else(Parser* p)
{
    if (p->current_token.type != TOK_NEWLINE) {
        return 0;
    }

    Token newline = p->current_token;
    int err = token_advance(p);
    if (err != 0) {
        return err;
    }

    if (p->current_token.type == TOK_KW_ELSE) {
        return 0;
    }

    /* not an else -> give the token back and restore newline */
    err = scanner_unget(&p->current_token);
    if (err != 0) {
        return err;
    }

    p->current_token = newline;
    return 0;
}

/* <if_stmt> -> TOK_KW_IF <expr> TOK_KW_THEN <branch> <else_part> */
static int parse_if(Parser* p, bool is_expr, AstNode** out_if)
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

    bool then_is_inline = (p->current_token.type != TOK_NEWLINE);

    err = parse_branch(p, &then_branch);
    if (err != 0) {
        free_ast(condition);
        free_ast(then_branch);
        return err;
    }

    if (then_is_inline) {
        err = skip_newline_before_else(p);
        if (err != 0) {
            free_ast(condition);
            free_ast(then_branch);
            return err;
        }
    }

    /* <else_part> -> TOK_KW_ELSE <else_body> */
    /* <else_part> -> ε */
    /* <else_body> -> <branch> */
    if (p->current_token.type == TOK_KW_ELSE) {
        err = token_advance(p); // consume TOK_KW_ELSE
        if (err != 0) {
            free_ast(condition);
            free_ast(then_branch);
            return err;
        }

        if (p->current_token.type == TOK_KW_IF) { /* else if */
            int else_line = current_line(p);
            AstNode* nested_if = NULL;

            err = parse_if(p, is_expr, &nested_if);
            if (err != 0) {
                free_ast(condition);
                free_ast(then_branch);
                free_ast(nested_if);
                return err;
            }

            else_branch = create_block_node(nested_if, else_line);
        } else {
            err = parse_branch(p, &else_branch);
            if (err != 0) {
                free_ast(condition);
                free_ast(then_branch);
                free_ast(else_branch);
                return err;
            }
        }
    } else if (is_expr) {
        /* <else_part> -> ε is not allowed in an expression */
        free_ast(condition);
        free_ast(then_branch);
        return ERROR_SYNTAX;
    }

    *out_if = create_if_node(condition, then_branch, else_branch, line);
    return 0;
}

/* public wrapper for parsing if used as an expression */
int parse_if_expr(Parser* p, AstNode** out_if)
{
    return parse_if(p, true, out_if);
}

/* <for_stmt> -> TOK_ID(for) <for_header> TOK_KW_DO <branch> */
/* <for_header> -> <generator> <guards> */
/* <for_header> -> TOK_NEWLINE TOK_INDENT <generator> TOK_NEWLINE <guard_lines> TOK_DEDENT */
static int parse_for(Parser* p, AstNode** out_for)
{
    int err;
    int line = current_line(p);
    char* var_name = NULL;
    AstNode* from = NULL;
    AstNode* to = NULL;
    AstNode* step = NULL;
    AstNode* guards = NULL;
    AstNode* guards_tail = NULL;
    AstNode* body = NULL;
    bool is_inclusive = true;
    bool is_multiline = false;

    err = token_advance(p); // consume "for"
    if (err != 0) {
        return err;
    }

    if (p->current_token.type == TOK_NEWLINE) {
        is_multiline = true;
        err = token_advance(p);
        if (err != 0) {
            return err;
        }

        err = token_expect(p, TOK_INDENT);
        if (err != 0) {
            return err;
        }
    }

    /* <generator> -> TOK_ID TOK_LT TOK_MINUS <expr> (TOK_ID(to) | TOK_ID(until)) <expr> <opt_by> */
    if (p->current_token.type != TOK_ID) {
        return ERROR_SYNTAX;
    }

    var_name = mem_string(p->current_token.str_value);
    if (var_name == NULL) {
        return ERROR_INTERNAL;
    }

    err = token_advance(p);
    if (err == 0) {
        err = token_expect(p, TOK_LT);
    }

    if (err == 0) {
        err = token_expect(p, TOK_MINUS);
    }

    if (err == 0) {
        err = expr_parse(p, &from);
    }

    if (err == 0 && !is_word(p, "to") && !is_word(p, "until")) {
        err = ERROR_SYNTAX;
    }

    if (err == 0) {
        is_inclusive = is_word(p, "to");
        err = token_advance(p);
    }

    /* <opt_by> -> TOK_ID(by) <expr> */
    /* <opt_by> -> ε */
    if (err == 0) {
        err = expr_parse(p, &to);
    }

    if (err == 0 && is_word(p, "by")) {
        err = token_advance(p);
        if (err == 0) {
            err = expr_parse(p, &step);
        }
    }

    if (err == 0 && is_multiline) {
        err = token_expect(p, TOK_NEWLINE);
    }

    /* <guards> -> <guard> <guards> */
    /* <guards> -> ε */
    /* <guard_lines> -> <guard> TOK_NEWLINE <guard_lines> */
    /* <guard_lines> -> ε */
    /* <guard> -> TOK_KW_IF <expr> */
    while (err == 0 && p->current_token.type == TOK_KW_IF) {
        AstNode* guard = NULL;

        err = token_advance(p); // consume TOK_KW_IF
        if (err == 0) {
            err = expr_parse(p, &guard);
        }

        if (err == 0 && is_multiline) {
            err = token_expect(p, TOK_NEWLINE);
        }

        if (err == 0) {
            if (guards == NULL) {
                guards = guard;
            } else {
                guards_tail->next = guard;
            }
            guards_tail = guard;
        } else {
            free_ast(guard);
        }
    }

    if (err == 0 && is_multiline) {
        err = token_expect(p, TOK_DEDENT);
    }

    if (err == 0) {
        err = token_expect(p, TOK_KW_DO);
    }

    if (err == 0) {
        err = parse_branch(p, &body);
    }

    if (err != 0) {
        free(var_name);
        free_ast(from);
        free_ast(to);
        free_ast(step);
        free_ast(guards);
        free_ast(body);
        return err;
    }

    *out_for = create_for_node(var_name, from, to, is_inclusive, step, guards, body, line);
    free(var_name);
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
/* <id_tail> -> TOK_ASSIGN <expr_or_call> */
/* <id_tail> -> <call_or_rest> */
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

    free(id_name);
    *out_id_stmt = node;
    return 0;
}

/* <expr_or_call> -> TOK_ID <call_or_rest> */
/* <expr_or_call> -> <expr_nonid> */
/* <expr_or_call> -> <if_stmt> */
static int parse_expr_or_call(Parser* p, AstNode** out_expr_or_call)
{
    if (p->current_token.type == TOK_KW_IF) {
        return parse_if(p, true, out_expr_or_call);
    }
    return expr_parse(p, out_expr_or_call);
}

/* <call_or_rest> -> <arg_lists> <expr_rest> */
/* <call_or_rest> -> <expr_rest> */
/* <arg_lists> -> TOK_LPAR <arg_list> TOK_RPAR <arg_lists_tail> */
/* <arg_lists_tail> -> TOK_LPAR <arg_list> TOK_RPAR <arg_lists_tail> */
/* <arg_lists_tail> -> ε */
/* <arg_list> -> <expr> <arg_tail> */
/* <arg_list> -> ε */
/* <arg_tail> -> TOK_COMMA <arg_after_comma> */
/* <arg_tail> -> ε */
/* <arg_after_comma> -> <expr> <arg_tail> */
/* <arg_after_comma> -> ε */
static int parse_call_or_rest(Parser* p, const char* name, int line, AstNode** out_call_or_rest)
{
    if (name == NULL) {
        return ERROR_INTERNAL;
    }
    return expr_parse_id(p, name, line, out_call_or_rest);
}