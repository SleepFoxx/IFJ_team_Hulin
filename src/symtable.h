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

/**
 *  Initialize symbol table
 *
 *  @return pointer to address or NULL if initialization failed
 */
symtable_t* symtable_init(void);

/**
 *  Free symbol table
 *
 *  @return true or false if table pointer is NULL
 */
bool symtable_free(symtable_t* symtable);

/**
 *  Insert new entry into symtable.
 *
 *  @param symtable Pointer to the symbol table
 *  @param key Identifier name of symbol
 *  @param data Value assinged to symbol
 *  @return ERROR_INTERNAL if internal error occurs,
 *          ERROR_REDEFINITION_SEMANTIC if entry with same key already exists in current scope,
 *          otherwise 0
 */
int symtable_insert(symtable_t* symtable, const char* key, SymbolTableEntry data);

/**
 *  Look for table entry based on key
 *
 *  @param symtable Pointer to the symbol table
 *  @param key Identifier name of symbol to look for
 *  @return pointer to data or
 *          NULL if not found
 */
SymbolTableEntry* symtable_lookup(symtable_t* symtable, const char* key);

/**
 *  Push a new scope level onto the symbol table
 *
 *  @param symtable Pointer to the symbol table
 *  @return true if the new scope was created,
 *          false on NULL pointer or memory allocation failure
 */
bool scope_push(symtable_t* symtable);
/**
 *  Pop the current scope level and free all its entries
 *
 *  @param symtable Pointer to the symbol table
 *  @return true if the scope was removed,
 *          false if symtable is NULL or already at root scope
 */
bool scope_pop(symtable_t* symtable);

#endif
