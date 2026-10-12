/*
 * Project: Implementation of a compiler for the IFJ26 language
 * File: scanner.h
 * Description: Lexical analyzer interface
 * Author: [Jakub Hulín] (xhulinj00)
 * Date: 11.10.2026
 */
#ifndef SCANNER_H
#define SCANNER_H

#include <stdio.h>

#include "token.h"

/* Initializes the scanner with the given input file */
void scanner_init(FILE* input_file);

/* Retrieves the next token from the input stream and stores it in token_out
 * Returns 0, ERROR_LEXICAL or ERROR_INTERNAL.
 * On error, token_out owns no memory. On success, str_value of TOK_ID and TOK_STRING is owned by the caller and released with token_free().
 * Otherwise, it is null.
 */
int scanner_next(Token* token_out);

/* Returns one token back, the next scanner_next() returns it again. */
int scanner_unget(Token* token);

/* Frees resources used by the scanner */
void scanner_free(void);

#endif