/*
 * Project: Implementation of a compiler for the IFJ26 language
 * File: builtins.h
 * Description: Implementation file for builtin functions
 * Author: [Michal Verčík] (xvercim00)
 * Date: 10.11.2026
 */

#include "builtins.h"
#include <stdio.h>

static void generate_builtin_print(void) {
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

static void generate_builtin_read_line(void) {
    printf(
        "LABEL __builtin_read_line\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n"
        "DEFVAR LF@val\n"
        "READ LF@val string\n"
        "DEFVAR LF@type\n"
        "TYPE LF@type LF@val\n"
        "JUMPIFEQ __builtin_read_line_empty LF@type string@nil\n"
        "PUSHS LF@val\n"
        "POPFRAME\n"
        "RETURN\n"

        "LABEL __builtin_read_line_empty\n"
        "PUSHS string@\n"
        "POPFRAME\n"
        "RETURN\n"
    );
}

static void generate_builtin_read_int(void) {
    printf(
        "LABEL __builtin_read_int\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n"
        "DEFVAR LF@val\n"
        "READ LF@val int\n"
        "DEFVAR LF@type\n"
        "TYPE LF@type LF@val\n"
        "JUMPIFEQ __builtin_read_int_error LF@type string@nil\n"
        "PUSHS LF@val\n"
        "POPFRAME\n"
        "RETURN\n"

        "LABEL __builtin_read_int_error\n"
        "PUSHS int@0\n"
        "POPFRAME\n"
        "RETURN\n"
    );
}

static void generate_builtin_read_double(void) {
    printf(
        "LABEL __builtin_read_double\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n"
        "DEFVAR LF@val\n"
        "READ LF@val double\n"
        "DEFVAR LF@type\n"
        "TYPE LF@type LF@val\n"
        "JUMPIFEQ __builtin_read_double_error LF@type string@nil\n"
        "PUSHS LF@val\n"
        "POPFRAME\n"
        "RETURN\n"

        "LABEL __builtin_read_double_error\n"
        "PUSHS float@0x0p+0\n"
        "POPFRAME\n"
        "RETURN\n"
    );
}

static void generate_builtin_to_str_int(void) {
    printf(
        "LABEL __builtin_to_str_int\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n"
        "DEFVAR LF@val\n"
        "POPS LF@val\n"
        "DEFVAR LF@res\n"
        "INT2STR LF@res LF@val\n"
        "PUSHS LF@res\n"
        "POPFRAME\n"
        "RETURN\n"
    );
}

static void generate_builtin_to_str_double(void) {
    printf(
        "LABEL __builtin_to_str_double\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n"
        "DEFVAR LF@val\n"
        "POPS LF@val\n"
        "DEFVAR LF@res\n"
        "FLOAT2STR LF@res LF@val\n"
        "PUSHS LF@res\n"
        "POPFRAME\n"
        "RETURN\n"
    );
}

static void generate_builtin_to_str_unit(void) {
    printf(
        "LABEL __builtin_to_str_unit\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n"
        "PUSHS string@()\n"
        "POPFRAME\n"
        "RETURN\n"
    );
}
