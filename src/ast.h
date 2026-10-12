/*
 * Project: Implementation of a compiler for the IFJ26 language
 * File: ast.h
 * Description: header file for ast
 * Author: [Ronnie Rybárik] (xrybarr00)
 * Date: 10.10.2026
 */

#ifndef AST_H
#define AST_H

#include <stdbool.h>
/* NODES */

typedef enum {
    /* program strucutre */
    AST_PROGRAM,
    AST_FUNC,
    AST_PARAM,
    AST_BLOCK,

    /* statements */
    AST_VAR_DEF,
    AST_ASSIGN,
    AST_IF,
    AST_WHILE,
    AST_RETURN,

    /* expressions */
    AST_INT_LIT,
    AST_DOUBLE_LIT,
    AST_STRING_LIT,
    AST_UNIT_LIT,
    AST_VAR,
    AST_UNARY,
    AST_BINARY,
    AST_CALL

} AstKind;

/* DATA TYPES */

typedef enum {
    AST_TYPE_UNKNOWN = 0,
    AST_TYPE_INT,
    AST_TYPE_DOUBLE,
    AST_TYPE_STRING,
    AST_TYPE_UNIT, /* result of a relational operator */
    AST_TYPE_BOOL

} AstType;

/* OPERATORS */

typedef enum {
    AST_OP_NEG,
    AST_OP_ADD,
    AST_OP_SUB,
    AST_OP_MUL,
    AST_OP_DIV,
    AST_OP_LT,
    AST_OP_LE,
    AST_OP_GT,
    AST_OP_GE,
    AST_OP_EQ,
    AST_OP_NEQ
} AstOp;

/* NODE STRUCTURE */

typedef struct AstNode AstNode;

struct AstNode {
    AstKind kind;
    int line; /* line of the source code */
    AstType type;
    AstNode* next;

    union {
        /* ast_program */
        struct {
            AstNode* first_child;
        } program;

        /* ast_func */
        struct {
            char* name;
            AstNode* first_param;
            AstType return_type;
            bool is_main;
            AstNode* block;
        } func;

        /* ast_param */
        struct {
            char* name;
            AstType param_type;
        } param;

        /* ast_block */
        struct {
            AstNode* first_statement;
        } block;

        /* ast_var_def */
        struct {
            char* name;
            bool is_mutable; /* true for var, false for val */
            AstType declared_type;
            AstNode* initial_value;
        } var_def;

        /* ast_assign */
        struct {
            char* name;
            AstNode* value;
        } assign;

        /* ast_if */
        struct {
            AstNode* condition;
            AstNode* then_branch;
            AstNode* else_branch;
        } if_stmt;

        /* ast_while */
        struct {
            AstNode* condition;
            AstNode* body;
        } while_stmt;

        /* ast_return */
        struct {
            AstNode* return_value;
        } return_stmt;

        /* ast_int_lit */
        struct {
            long long value;
        } int_lit;

        /* ast_double_lit */
        struct {
            double value;
        } double_lit;

        /* ast_string_lit */
        struct {
            char* value;
        } string_lit;

        /* ast_var */
        struct {
            char* name;
        } var;

        /* ast_unary */
        struct {
            AstOp op;
            AstNode* operand;
        } unary;

        /* ast_binary */
        struct {
            AstOp op; /* any operator except AST_OP_NEG */
            AstNode* left;
            AstNode* right;
        } binary;

        /* ast_call */
        struct {
            char* name;
            AstNode* first_arg;
        } call;
    };
};

#endif