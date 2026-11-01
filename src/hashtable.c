/*
 * Project: Implementation of a compiler for the IFJ26 language
 * File: hashtable.c
 * Description: Hashtable implementation for symbol table
 * Author: [Martin Synák] (xsynakm00)
 * Date: 31.10.2026
 */

#include "hashtable.h"
#include "stdlib.h"

/**
 *  Hash function for keys using the djb2 algorithm.
 */
unsigned long hash(unsigned char* key)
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
bool init_hash_table(HashTable* hash_table, int initial_capacity)
{
    hash_table->slots = (Slot*)malloc(sizeof(Slot) * initial_capacity);
    if (hash_table->slots == NULL) {
        return false;
    }

    for (int i = 0; i < initial_capacity; i++) {
        hash_table->slots[i].key = NULL;
        hash_table->slots[i].status = SLOT_EMPTY;
    }

    hash_table->capacity = initial_capacity;
    hash_table->size = 0;

    return true;
}

/**
 *  Resizes the hash table to double its current capacity.
 */
bool resize_table(HashTable* hash_table)
{
    int new_capacity = hash_table->capacity * 2;

    Slot* slots = (Slot*)malloc(sizeof(Slot) * new_capacity);
    if (slots == NULL) {
        return false;
    }

    // Initialize new slots
    for (int i = 0; i < new_capacity; i++) {
        slots[i].key = NULL;
        slots[i].status = SLOT_EMPTY;
    }

    // Find taken slots
    for (int i = 0; i < hash_table->capacity; i++) {
        // if slot is taken, rehash and insert into new slots
        if (hash_table->slots[i].status == SLOT_TAKEN) {
            char* slot_key = hash_table->slots[i].key;
            SymbolTableEntry slot_data = hash_table->slots[i].data;

            unsigned long key_hash = hash(slot_key) % new_capacity;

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
 */
void free_hash_table(HashTable* hash_table)
{
    for (int i = 0; i < hash_table->capacity; i++) {
        if (hash_table->slots[i].status == SLOT_TAKEN) {
            free(hash_table->slots[i].key);
        }
    }
    free(hash_table->slots);
}