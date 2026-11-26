/*
 * Project: Implementation of a compiler for the IFJ26 language
 * File: symtable.c
 * Description: Symbol table implementation
 * Author: [Martin Synák] (xsynakm00)
 * Date: 28.10.2026
 */

#include "symtable.h"
#include "error.h"
#include <stdlib.h>
#include <string.h>

#define INITIAL_TABLE_CAPACITY 16
#define HASH_NUMBER 5381
#define CAPACITY_MULTIPLIER 2
#define RESIZE_THRESHOLD 0.75
#define MIN_SCOPE_LEVEL 0

typedef enum {
    SLOT_EMPTY,
    SLOT_TAKEN,
} SlotStatus;

typedef struct {
    char* key;
    SymbolTableEntry* data;
    SlotStatus status;
} Slot;

typedef struct {
    Slot* slots;
    int capacity;
    int size;
} HashTable;

typedef struct symtable_t {
    HashTable* table;
    int scope_level;
    int max_scope_level;
} symtable_t;

/**
 *  Hash function for keys using the djb2 algorithm.
 *
 *  @param key Identifier name to be hashed
 *  @return unsigned long hash
 */
static unsigned long hash_key(const char* key)
{
    unsigned long hash = HASH_NUMBER;
    int c;

    while ((c = *key++) != '\0') {
        hash = ((hash << 5) + hash) + c; /* hash * 33 + c */
    }

    return hash;
}

/**
 *  Initializes a hash table with the specified initial capacity.
 *
 *  @param hash_table Pointer to hashtable to be initialized
 *  @param initial_capacity Initial capacity of hashtable
 *  @return True
 *          False if malloc fails
 */
static bool init_hash_table(HashTable* hash_table, int initial_capacity)
{
    hash_table->slots = (Slot*)malloc(sizeof(Slot) * initial_capacity);
    if (hash_table->slots == NULL) {
        return false;
    }

    for (int i = 0; i < initial_capacity; i++) {
        hash_table->slots[i].key = NULL;
        hash_table->slots[i].data = NULL;
        hash_table->slots[i].status = SLOT_EMPTY;
    }

    hash_table->capacity = initial_capacity;
    hash_table->size = 0;

    return true;
}

/**
 *  Resizes the hash table to double its current capacity.
 *
 *  @param hash_table Pointer to hashtable to double its capacity
 *  @return True
 *          False if malloc fails
 */
static bool resize_hash_table(HashTable* hash_table)
{
    int new_capacity = hash_table->capacity * CAPACITY_MULTIPLIER;

    Slot* slots = (Slot*)malloc(sizeof(Slot) * new_capacity);
    if (slots == NULL) {
        return false;
    }

    // Initialize new slots
    for (int i = 0; i < new_capacity; i++) {
        slots[i].key = NULL;
        slots[i].data = NULL;
        slots[i].status = SLOT_EMPTY;
    }

    // Find taken slots
    for (int i = 0; i < hash_table->capacity; i++) {
        // if slot is taken, rehash and insert into new slots
        if (hash_table->slots[i].status == SLOT_TAKEN) {
            char* slot_key = hash_table->slots[i].key;
            SymbolTableEntry* slot_data = hash_table->slots[i].data;

            unsigned long key_hash = hash_key((const char*)slot_key) % new_capacity;

            while (slots[key_hash].status != SLOT_EMPTY) {
                key_hash = (key_hash + 1) % new_capacity;
            }

            slots[key_hash].key = slot_key;
            slots[key_hash].data = slot_data;
            slots[key_hash].status = SLOT_TAKEN;
        }
    }

    free(hash_table->slots);
    hash_table->slots = slots;
    hash_table->capacity = new_capacity;

    return true;
}

/**
 *  Frees the memory of hash table and its slots.
 *
 *  @param hash_table Pointer to hashtable to be freed
 *  @return True
 */
static bool free_hash_table(HashTable* hash_table)
{
    for (int i = 0; i < hash_table->capacity; i++) {
        if (hash_table->slots[i].status == SLOT_TAKEN) {
            free(hash_table->slots[i].key);
            free(hash_table->slots[i].data);
        }
    }
    free(hash_table->slots);
    return true;
}

symtable_t* symtable_init(void)
{
    symtable_t* symtable = (symtable_t*)malloc(sizeof(symtable_t));
    if (symtable == NULL) {
        return NULL;
    }

    symtable->scope_level = 0;
    symtable->max_scope_level = 1;

    symtable->table = (HashTable*)malloc(sizeof(HashTable) * symtable->max_scope_level);
    if (symtable->table == NULL) {
        free(symtable);
        return NULL;
    }

    if (!init_hash_table(&symtable->table[0], INITIAL_TABLE_CAPACITY)) {
        free(symtable->table);
        free(symtable);
        return NULL;
    }

    return symtable;
}

bool symtable_free(symtable_t* symtable)
{
    if (symtable == NULL) {
        return false;
    }

    for (int i = symtable->max_scope_level - 1; i >= 0; i--) {
        free_hash_table(&symtable->table[i]);
    }
    free(symtable->table);
    free(symtable);
    return true;
}

int symtable_insert(symtable_t* symtable, const char* key, SymbolTableEntry data)
{
    if (symtable == NULL || key == NULL) {
        return ERROR_INTERNAL;
    }

    HashTable* current_symtable = &symtable->table[symtable->scope_level];

    // if too full, resize table
    if ((float)current_symtable->size / current_symtable->capacity > RESIZE_THRESHOLD) {
        if (!resize_hash_table(current_symtable)) {
            return ERROR_INTERNAL;
        }
    }

    unsigned long key_hash = hash_key(key) % current_symtable->capacity;

    // if slot is already taken return
    while (current_symtable->slots[key_hash].status != SLOT_EMPTY) {
        if (current_symtable->slots[key_hash].status == SLOT_TAKEN && strcmp(current_symtable->slots[key_hash].key, key) == 0) {
            return ERROR_REDEFINITION_SEMANTIC;
        }
        key_hash = (key_hash + 1) % current_symtable->capacity;
    }

    size_t key_length = strlen(key) + 1;
    current_symtable->slots[key_hash].key = malloc(key_length);
    if (current_symtable->slots[key_hash].key == NULL) {
        return ERROR_INTERNAL;
    }
    memcpy(current_symtable->slots[key_hash].key, key, key_length);

    current_symtable->slots[key_hash].data = malloc(sizeof(SymbolTableEntry));
    if (current_symtable->slots[key_hash].data == NULL) {
        free(current_symtable->slots[key_hash].key);
        return ERROR_INTERNAL;
    }
    memcpy(current_symtable->slots[key_hash].data, &data, sizeof(SymbolTableEntry));
    current_symtable->slots[key_hash].status = SLOT_TAKEN;
    current_symtable->size++;
    return 0;
}

SymbolTableEntry* symtable_lookup(symtable_t* symtable, const char* key)
{
    if (symtable == NULL || key == NULL) {
        return NULL;
    }

    for (int i = symtable->scope_level; i >= MIN_SCOPE_LEVEL; i--) {
        HashTable* current_symtable = &symtable->table[i];
        unsigned long key_hash = hash_key(key) % current_symtable->capacity;

        // Loop throught to find slot with matching key
        while (current_symtable->slots[key_hash].status != SLOT_EMPTY) {
            if (current_symtable->slots[key_hash].status == SLOT_TAKEN && strcmp(current_symtable->slots[key_hash].key, key) == 0) {
                return current_symtable->slots[key_hash].data;
            }
            key_hash = (key_hash + 1) % current_symtable->capacity;
        }
    }

    return NULL;
}

bool scope_push(symtable_t* symtable)
{
    if (symtable == NULL) {
        return false;
    }

    symtable->scope_level++;
    if (symtable->scope_level >= symtable->max_scope_level) {
        // Double the size and reallocate the table array
        int new_max_scope_level = symtable->max_scope_level * 2;
        HashTable* new_table = realloc(symtable->table, sizeof(HashTable) * new_max_scope_level);
        if (new_table == NULL) {
            symtable->scope_level--;
            return false;
        }
        symtable->table = new_table;

        // Initialize new hash tables for the new scope levels
        for (int i = symtable->max_scope_level; i < new_max_scope_level; i++) {
            // if failed, free and return
            if (!init_hash_table(&symtable->table[i], INITIAL_TABLE_CAPACITY)) {
                for (int j = symtable->max_scope_level; j < i; j++) {
                    free_hash_table(&symtable->table[j]);
                }
                symtable->scope_level--;
                return false;
            }
        }
        symtable->max_scope_level = new_max_scope_level;
    }
    return true;
}

bool scope_pop(symtable_t* symtable)
{
    if (symtable == NULL || symtable->scope_level <= MIN_SCOPE_LEVEL) {
        return false;
    }

    HashTable* current_table = &symtable->table[symtable->scope_level];

    for (int i = 0; i < current_table->capacity; i++) {
        if (current_table->slots[i].status == SLOT_TAKEN) {
            free(current_table->slots[i].key);
            free(current_table->slots[i].data);

            current_table->slots[i].key = NULL;
            current_table->slots[i].data = NULL;
            current_table->slots[i].status = SLOT_EMPTY;
        }
    }

    current_table->size = 0;
    symtable->scope_level--;
    return true;
}