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

/**
 *  Hash function for keys using the djb2 algorithm.
 */
static unsigned long hash(unsigned char* key)
{
    unsigned long hash = 5381;
    int c;

    while ((c = *key++) != '\0') {
        hash = ((hash << 5) + hash) + c; /* hash * 33 + c */
    }

    return hash;
}

/**
 *  Initializes a hash table with the specified initial capacity.
 */
static bool init_hash_table(HashTable* table, int initial_capacity)
{
    table->slots = (Slot*)malloc(sizeof(Slot) * initial_capacity);
    if (table->slots == NULL) {
        return false;
    }

    for (int i = 0; i < initial_capacity; i++) {
        table->slots[i].key = NULL;
        table->slots[i].status = SLOT_EMPTY;
    }

    table->capacity = initial_capacity;
    table->size = 0;

    return true;
}

/**
 *  Resizes the hash table to double its current capacity.
 */
static bool resize_table(HashTable* table)
{
    int new_capacity = table->capacity * 2;

    Slot* slots = (Slot*)malloc(sizeof(Slot) * new_capacity);
    if (slots == NULL) {
        return false;
    }

    for (int i = 0; i < new_capacity; i++) {
        slots[i].key = NULL;
        slots[i].status = SLOT_EMPTY;
    }

    for (int i = 0; i < table->capacity; i++) {
        if (table->slots[i].status == SLOT_TAKEN) {
            char* slot_key = table->slots[i].key;
            SymbolTableEntry slot_data = table->slots[i].data;

            unsigned long key_hash = hash(slot_key) % new_capacity;

            while (slots[key_hash].status != SLOT_EMPTY) {
                key_hash = (key_hash + 1) % new_capacity;
            }

            slots[key_hash].key = slot_key;
            slots[key_hash].data = slot_data;
            slots[key_hash].status = SLOT_TAKEN;
        }
    }

    free(table->slots);
    table->slots = slots;
    table->capacity = new_capacity;

    return true;
}

/**
 *  Frees the memory of hash table and its slots.
 */
static void free_hash_table(HashTable* table)
{
    for (int i = 0; i < table->capacity; i++) {
        if (table->slots[i].status == SLOT_TAKEN) {
            free(table->slots[i].key);
        }
    }
    free(table->slots);
}