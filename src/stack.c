/*
 * Project: Implementation of a compiler for the IFJ26 language
 * File: stack.c
 * Description: Stack of the precedence parser
 * Author: [Jakub Hulín] (xhulinj00)
 * Date: 08.11.2026
 */
#include "stack.h"
#include "error.h"

#include <stdlib.h>

#define STACK_INIT_CAPACITY 16

void stack_init(Stack* stack)
{
    stack->items = NULL;
    stack->top = 0;
    stack->capacity = 0;
}

/* Make room for one more item, if stack is full, double its capacity
 * return 0 or ERROR_INTERNAL if realloc fails
 */
static int stack_grow(Stack* stack)
{
    if (stack->top < stack->capacity) {
        return 0;
    }
    int new_capacity = (stack->capacity == 0) ? STACK_INIT_CAPACITY : stack->capacity * 2;
    StackItem* new_items = realloc(stack->items, (size_t)new_capacity * sizeof(StackItem));
    if (new_items == NULL) {
        return ERROR_INTERNAL;
    }
    stack->items = new_items;
    stack->capacity = new_capacity;
    return 0;
}

int stack_push(Stack* stack, StackItem item)
{
    if (stack_grow(stack) != 0) {
        return ERROR_INTERNAL;
    }
    stack->items[stack->top++] = item;
    return 0;
}

StackItem stack_pop(Stack* stack)
{
    return stack->items[--stack->top];
}

StackItem* stack_top(Stack* stack)
{
    if (stack->top == 0) {
        return NULL;
    }
    return &stack->items[stack->top - 1];
}

StackItem* stack_top_term(Stack* stack)
{
    for (int i = stack->top - 1; i >= 0; i--) {
        if (stack->items[i].kind == ITEM_TERM) {
            return &stack->items[i];
        }
    }
    return NULL;
}

int stack_insert_handle(Stack* stack)
{
    int pos = stack->top;
    while (pos > 0 && stack->items[pos - 1].kind != ITEM_TERM) {
        pos--;
    }
    if (stack_grow(stack) != 0) {
        return ERROR_INTERNAL;
    }
    for (int i = stack->top; i > pos; i--) {
        stack->items[i] = stack->items[i - 1];
    }
    stack->items[pos] = (StackItem) { .kind = ITEM_HANDLE, .sym = PREC_DOLLAR, .node = NULL, .line = 0 };
    stack->top++;
    return 0;
}

void stack_free(Stack* stack)
{
    for (int i = 0; i < stack->top; i++) {
        free_ast(stack->items[i].node);
    }
    free(stack->items);
    stack_init(stack);
}
