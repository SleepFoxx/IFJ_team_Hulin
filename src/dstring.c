/*
 * Project: Implementation of a compiler for the IFJ26 language
 * File: dstring.c
 * Description: Dynamic string implementation
 * Author: [Jakub Hulín] (xhulinj00)
 * Date: 12.10.2026
 */

#include "dstring.h"

#include <stdlib.h>
#include <string.h>

#include "error.h"

#define DSTRING_INITIAL_CAPACITY 16

/* Checks that buffer has at least the size needed to save
 * Return 0 or ERROR_INTERNAL
 */
static int dstring_reserve(DString* str, size_t needed)
{
    if (needed <= str->capacity) {
        return 0;
    }

    size_t new_capacity = 2 * needed;
    char* new_data = realloc(str->data, new_capacity);
    if (new_data == NULL) {
        return ERROR_INTERNAL;
    }

    str->data = new_data;
    str->capacity = new_capacity;
    return 0;
}

int dstring_init(DString* str)
{
    str->length = 0;
    str->data = malloc(DSTRING_INITIAL_CAPACITY);
    if (str->data == NULL) {
        str->capacity = 0;
        return ERROR_INTERNAL;
    }

    str->capacity = DSTRING_INITIAL_CAPACITY;
    str->data[0] = '\0';
    return 0;
}

int dstring_append_char(DString* str, char c)
{
    if (dstring_reserve(str, str->length + 2) != 0) {
        return ERROR_INTERNAL;
    }

    str->data[str->length] = c;
    str->length++;
    str->data[str->length] = '\0';
    return 0;
}

int dstring_append_str(DString* str, const char* s)
{
    size_t n = strlen(s);
    if (dstring_reserve(str, str->length + n + 1) != 0) {
        return ERROR_INTERNAL;
    }

    memcpy(str->data + str->length, s, n + 1);
    str->length += n;
    return 0;
}

void dstring_clear(DString* str)
{
    str->length = 0;
    str->data[0] = '\0';
}

void dstring_free(DString* str)
{
    free(str->data);
    str->data = NULL;
    str->length = 0;
    str->capacity = 0;
}

const char* dstring_cstr(const DString* str)
{
    return str->data;
}

size_t dstring_len(const DString* str)
{
    return str->length;
}

char* dstring_copy(const DString* str)
{
    char* copy = malloc(str->length + 1);
    if (copy == NULL) {
        return NULL;
    }

    memcpy(copy, str->data, str->length + 1);
    return copy;
}