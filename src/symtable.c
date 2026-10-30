/*
 * Project: Implementation of a compiler for the IFJ26 language
 * File: symtable.c
 * Description: Hashtable implementation for symbol table
 * Author: [Martin Synák] (xsynakm00)
 * Date: 08.10.2026
 */

#include "symtable.h"
#include <stdlib.h>

typedef enum {
    SLOT_EMPTY,
    SLOT_TAKEN,
    SLOT_DELETED
} SlotStatus;

typedef struct {
    char* key;
    SymbolTableEntry data;
    SlotStatus status;
} Slot;

typedef struct {
    Slot* slots;
    int capacity;
    int size;
} HashTable;

struct symtable_t {
    HashTable* table; // Array of hashtables for shadowing scopes
    int scope_level;
    int max_scope_level;
};