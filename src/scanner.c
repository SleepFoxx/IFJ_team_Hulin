/*
 * Project: Implementation of a compiler for the IFJ26 language
 * File: scanner.c
 * Description: Lexical analyzer
 * Author: [Jakub Hulín] (xhulinj00)
 * Date: 12.10.2026
 */
#include "scanner.h"

#include <ctype.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "dstring.h"
#include "error.h"

/* Basic states of the automaton */
typedef enum {
    STATE_START,
    STATE_ID,
} ScannerState;

static const struct {
    const char* word;
    TokenType type;
} keywords[] = {
    { "def", TOK_KW_DEF },
    { "do", TOK_KW_DO },
    { "Double", TOK_KW_DOUBLE },
    { "Int", TOK_KW_INT },
    { "String", TOK_KW_STRING },
    { "if", TOK_KW_IF },
    { "else", TOK_KW_ELSE },
    { "then", TOK_KW_THEN },
    { "import", TOK_KW_IMPORT },
    { "return", TOK_KW_RETURN },
    { "Unit", TOK_KW_UNIT },
    { "val", TOK_KW_VAL },
    { "var", TOK_KW_VAR },
    { "while", TOK_KW_WHILE },
};