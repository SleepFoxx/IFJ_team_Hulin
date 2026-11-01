/*
 * Project: Implementation of a compiler for the IFJ26 language
 * File: symtable.h
 * Description: Symbol table header file
 * Author: [Martin Synák] (xsynakm00)
 * Date: 08.10.2026
 */

#ifndef SYMTABLE_H
#define SYMTABLE_H

#include "hashtable.h"
#include <stdbool.h>

typedef enum {
    TYPE_INT,
    TYPE_DOUBLE,
    TYPE_STRING,
    TYPE_UNIT,
    TYPE_UNKNOWN
} SymbolType;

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
    SymbolType type;
} FuncParam;

typedef struct {
    char* name;
    char* codegen_name;
    SymbolType type;
    SymbolKind kind;
    Mutability mutability;

    int param_count;
    FuncParam* params;

    bool is_defined;
    bool is_used;

} SymbolTableEntry;

typedef struct {
    HashTable* table;
    int scope_level;
    int max_scope_level;
} symtable_t;

symtable_t* symtable_init();
void symtable_free(symtable_t* table);

bool symtable_insert(symtable_t* table, const char* key, SymbolTableEntry data);

SymbolTableEntry* symtable_lookup(symtable_t* table, const char* key);

void scope_push(symtable_t* table);
void scope_pop(symtable_t* table);

#endif
