/*
 * Project: Implementation of a compiler for the IFJ26 language
 * File: dstring.h
 * Description: Dynamic string implementation
 * Author: [Jakub Hulín] (xhulinj00)
 * Date: 12.10.2026
 */

#ifndef DSTRING_H
#define DSTRING_H

#include <stddef.h>

typedef struct {
    char* data;
    size_t length;
    size_t capacity;
} DString;

/* Initializes a new empty dynamic string 
 * Returns 0 or ERROR_INTERNAL
 */
int dstring_init(DString* str);

/* Appends a character to the end of the dynamic string 
 * Returns 0 or ERROR_INTERNAL
 */
int dstring_append_char(DString* str, char c);

/* Appends a null terminated string 
 * Returns 0 or ERROR_INTERNAL
 */
int dstring_append_str(DString* str, const char* s);

/* Empties the dynamic string */
void dstring_clear(DString* str);

/* Frees the dynamic string */
void dstring_free(DString* str);

/* Returns the null terminated content */
const char* dstring_cstr(const DString* str);

/* Returns the number of chars without terminating */
size_t dstring_len(const DString* str);

/* Returns a copy of the dynamic string 
 * Caller releases with free() 
 */
char* dstring_copy(const DString* str);

#endif
