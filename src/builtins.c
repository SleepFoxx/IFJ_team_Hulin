/*
 * Project: Implementation of a compiler for the IFJ26 language
 * File: builtins.h
 * Description: Implementation file for builtin functions
 * Author: [Michal Verčík] (xvercim00)
 * Date: 10.11.2026
 */

#include "builtins.h"
#include <stdio.h>

void generate_builtin_print(void) {
    printf(
        "LABEL __builtin_print\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n"
        "DEFVAR LF@val\n"
        "POPS LF@val\n"
        "WRITE LF@val\n"
        "POPFRAME\n"
        "RETURN\n"
    );
}
