/*
 * Project: Implementation of a compiler for the IFJ26 language
 * File: symtable.h
 * Description: Symbol table header file
 * Author: [Martin Synák] (xsynakm00)
 * Date: 08.10.2026
 */

#ifndef SYMTABLE_H
#define SYMTABLE_H

#include "ast.h"
#include <stdbool.h>

typedef enum {
    KIND_VARIABLE,
    KIND_FUNCTION,
    KIND_PARAMETER
} SymbolKind;

typedef enum {
    MUTABLE,
    IMMUTABLE
} Mutability;

typedef struct {
    char* name;
    AstType type;
} FuncParam;

/**
 *  Symtable entry structure
 *
 *  MEMORY:
 *  Symbol table is not owner of pointer 'name' and 'codegen_name' and 'params'
 *  So no function in symtable.c should free them, they should be freed by owner!
 */
typedef struct {
    char* name;

    AstType type;
    SymbolKind kind;
    Mutability mutability;

    int param_count;
    FuncParam* params;

    bool is_analyzed;
    bool is_analyzing;
    AstNode* ast_node;
    bool is_defined;
    bool is_used;
    int local_id;

} SymbolTableEntry;

typedef struct symtable_t symtable_t;

symtable_t* symtable_init(void);
bool symtable_free(symtable_t* table);

int symtable_insert(symtable_t* table, const char* key, SymbolTableEntry data);

SymbolTableEntry* symtable_lookup(symtable_t* table, const char* key);

bool scope_push(symtable_t* table);
bool scope_pop(symtable_t* table);

#endif
