/*
 * Project: Implementation of a compiler for the IFJ26 language
 * File: error.h
 * Description: Error return codes
 * Author: [Martin Synák] (xsynakm00)
 * Date: 08.10.2026
 */

#ifndef ERROR_H
#define ERROR_H

typedef enum {
    ERROR_LEXICAL = 1,
    ERROR_SYNTAX = 2,
    ERROR_UNDEFINED_SEMANTIC = 3,
    ERROR_REDEFINITION_SEMANTIC = 4,
    ERROR_FUNCTION_SEMANTIC = 5,
    ERROR_TYPE_SEMANTIC = 6,
    ERROR_WRITE_SEMANTIC = 7,
    ERROR_OTHER_SEMANTIC = 10,

    ERROR_RUNTIME = 40,

    ERROR_INTERNAL = 99

} ErrorCode;

#endif