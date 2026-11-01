/*
 * Project: Implementation of a compiler for the IFJ26 language
 * File: hashtable.h
 * Description: Hashtable declaration for symbol table
 * Author: [Martin Synák] (xsynakm00)
 * Date: 31.10.2026
 */

#ifndef HASHTABLE_H
#define HASHTABLE_H

#include "symtable.h"
#include <stdbool.h>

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

unsigned long hash(unsigned char* key);
bool init_hash_table(HashTable* hash_table, int initial_capacity);
bool resize_table(HashTable* hash_table);
void free_hash_table(HashTable* hash_table);

#endif