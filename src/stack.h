/*
 * Project: Implementation of a compiler for the IFJ26 language
 * File: stack.h
 * Description: Stack of the precedence parser
 * Author: [Jakub Hulín] (xhulinj00)
 * Date: 08.11.2026
 */
#ifndef STACK_H
#define STACK_H

#include "ast.h"

/* Terminals of the precedence table */
typedef enum {
    PREC_UMINUS,
    PREC_PLUS,
    PREC_MINUS,
    PREC_MUL,
    PREC_DIV,
    PREC_LT,
    PREC_LE,
    PREC_GT,
    PREC_GE,
    PREC_EQ,
    PREC_NEQ,
    PREC_LPAR,
    PREC_RPAR,
    PREC_ID,
    PREC_DOLLAR,
    PREC_NOT,
    PREC_AND,
    PREC_OR,
    PREC_COUNT
} PrecSymbol;

/* What is in one stack cell */
typedef enum {
    ITEM_TERM,
    ITEM_EXPR,
    ITEM_HANDLE
} ItemKind;

typedef struct {
    ItemKind kind;
    PrecSymbol sym;
    AstNode* node;
    int line;
} StackItem;

typedef struct {
    StackItem* items;
    int top;
    int capacity;
} Stack;

/* Initialize empty stack */
void stack_init(Stack* stack);

/* Push item on top, return 0 or ERROR_INTERNAL */
int stack_push(Stack* stack, StackItem item);

/* Pop item from tom and returns it */
StackItem stack_pop(Stack* stack);

/* Returns pointer to the top item, NULL for empty stack */
StackItem* stack_top(Stack* stack);

/* Returns pointer to the top terminal item, NULL for empty stack */
StackItem* stack_top_term(Stack* stack);

/* Inserts a handle on top of the stack, 0 or ERROR_INTERNAL */
int stack_insert_handle(Stack* stack);

/* Frees the stack */
void stack_free(Stack* stack);

#endif
