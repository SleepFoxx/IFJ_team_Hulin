/*
 * Project: Implementation of a compiler for the IFJ26 language
 * File: symtable.c
 * Description: Symbol table implementation
 * Author: [Martin Synák] (xsynakm00)
 * Date: 28.10.2026
 */

#include "symtable.h"
#include "hashtable.h"
#include <stdlib.h>
#include <string.h>

/**
 *  Initialize symbol table
 */
symtable_t* symtable_init()
{
    symtable_t* symtable = (symtable_t*)malloc(sizeof(symtable_t));
    if (symtable == NULL) {
        return NULL;
    }

    symtable->scope_level = 0;
    symtable->max_scope_level = 10; // Initial max scope level

    symtable->table = (HashTable*)malloc(sizeof(HashTable) * symtable->max_scope_level);
    if (symtable->table == NULL) {
        free(symtable);
        return NULL;
    }

    for (int i = 0; i < symtable->max_scope_level; i++) {
        if (!init_hash_table(&symtable->table[i], 16)) { // Initial capacity of 16
            for (int j = 0; j < i; j++) {
                free_hash_table(&symtable->table[j]);
            }
            free(symtable->table);
            free(symtable);
            return NULL;
        }
    }

    return symtable;
}

/**
 * Free symtable
 */
void symtable_free(symtable_t* symtable)
{
    if (symtable == NULL) {
        return;
    }

    for (int i = 0; i < symtable->max_scope_level; i++) {
        free_hash_table(&symtable->table[i]);
    }
    free(symtable->table);
    free(symtable);
}

bool symtable_insert(symtable_t* symtable, const char* key, SymbolTableEntry data)
{
    if (symtable == NULL || key == NULL) {
        return false;
    }

    HashTable* current_symtable = &symtable->table[symtable->scope_level];

    // if too full, resize table
    if ((float)current_symtable->size / current_symtable->capacity > 0.75) {
        if (!resize_table(current_symtable)) {
            return false;
        }
    }

    unsigned long key_hash = hash((unsigned char*)key) % current_symtable->capacity;

    // if slot is already taken return
    while (current_symtable->slots[key_hash].status != SLOT_EMPTY) {
        if (current_symtable->slots[key_hash].status == SLOT_TAKEN && strcmp(current_symtable->slots[key_hash].key, key) == 0) {
            return false;
        }
        key_hash = (key_hash + 1) % current_symtable->capacity;
    }

    current_symtable->slots[key_hash].key = strdup(key);
    if (current_symtable->slots[key_hash].key == NULL) {
        return false;
    }
    current_symtable->slots[key_hash].data = data;
    current_symtable->slots[key_hash].status = SLOT_TAKEN;
    current_symtable->size++;
    return true;
}

SymbolTableEntry* symtable_lookup(symtable_t* symtable, const char* key)
{
    if (symtable == NULL || key == NULL) {
        return NULL;
    }

    for (int i = symtable->scope_level; i >= 0; i--) {
        HashTable* current_symtable = &symtable->table[i];
        unsigned long key_hash = hash((unsigned char*)key) % current_symtable->capacity;

        // Loop throught to find slot with matching key
        while (current_symtable->slots[key_hash].status != SLOT_EMPTY) {
            if (current_symtable->slots[key_hash].status == SLOT_TAKEN && strcmp(current_symtable->slots[key_hash].key, key) == 0) {
                return &current_symtable->slots[key_hash].data;
            }
            key_hash = (key_hash + 1) % current_symtable->capacity;
        }
    }

    return NULL;
}

void scope_push(symtable_t* symtable)
{
    if (symtable == NULL) {
        return;
    }

    symtable->scope_level++;
    if (symtable->scope_level >= symtable->max_scope_level) {
        // Double the size and reallocate the table array
        int new_max_scope_level = symtable->max_scope_level * 2;
        HashTable* new_table = (HashTable*)realloc(symtable->table, sizeof(HashTable) * new_max_scope_level);
        if (new_table == NULL) {
            symtable->scope_level--;
            return;
        }
        symtable->table = new_table;

        // Initialize new hash tables for the new scope levels
        for (int i = symtable->max_scope_level; i < new_max_scope_level; i++) {
            // if failed, free and return
            if (!init_hash_table(&symtable->table[i], 16)) {
                for (int j = symtable->max_scope_level; j < i; j++) {
                    free_hash_table(&symtable->table[j]);
                }
                symtable->scope_level--;
                return;
            }
        }
        symtable->max_scope_level = new_max_scope_level;
    }
}

void scope_pop(symtable_t* symtable)
{
    if (symtable == NULL || symtable->scope_level < 0) {
        return;
    }

    free_hash_table(&symtable->table[symtable->scope_level]);
    symtable->scope_level--;
}