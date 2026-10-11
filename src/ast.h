/*
* Project: Implementation of a compiler for the IFJ26 language
* File: ast.h
* Description: header file for ast
* Author: [Ronnie Rybárik] (xrybarr00)
* Date: 10.10.2026
*/

#ifndef AST_H
#define AST_H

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

} AstNode;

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

typedef enum{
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

#endif