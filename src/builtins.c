/*
 * Project: Implementation of a compiler for the IFJ26 language
 * File: builtins.h
 * Description: Implementation file for builtin functions
 * Author: [Michal Verčík] (xvercim00)
 * Date: 10.11.2026
 */

#include "builtins.h"
#include <stdio.h>

static void generate_builtin_print(void);
static void generate_builtin_read_line(void);
static void generate_builtin_read_int(void);
static void generate_builtin_read_double(void);
static void generate_builtin_to_str_int(void);
static void generate_builtin_to_str_double(void);
static void generate_builtin_to_str_unit(void);
static void generate_builtin_to_int(void);
static void generate_builtin_str_length(void);
static void generate_builtin_substr(void);
static void generate_builtin_ord(void);
static void generate_builtin_chr(void);

void generate_builtin_function_definitions(void) {
    generate_builtin_print();
    generate_builtin_read_line();
    generate_builtin_read_int();
    generate_builtin_read_double();
    generate_builtin_to_str_int();
    generate_builtin_to_str_double();
    generate_builtin_to_str_unit();
    generate_builtin_to_int();
    generate_builtin_str_length();
    generate_builtin_substr();
    generate_builtin_ord();
    generate_builtin_chr();
}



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

static void generate_builtin_to_int(void) {
    printf(
        "LABEL __builtin_to_int\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n"
        "DEFVAR LF@val\n"
        "POPS LF@val\n"
        "DEFVAR LF@res\n"
        "FLOAT2INT LF@res LF@val\n"
        "PUSHS LF@res\n"
        "POPFRAME\n"
        "RETURN\n"
    );
}

static void generate_builtin_str_length(void) {
    printf(
        "LABEL __builtin_str_length\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n"
        "DEFVAR LF@val\n"
        "POPS LF@val\n"
        "DEFVAR LF@res\n"
        "STRLEN LF@res LF@val\n"
        "PUSHS LF@res\n"
        "POPFRAME\n"
        "RETURN\n"
    );
}

static void generate_builtin_substr(void) {
    printf(
        "LABEL __builtin_substr\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n"
        "DEFVAR LF@end\n"
        "POPS LF@end\n"

        "DEFVAR LF@is_less\n"
        "LT LF@is_less LF@end int@0\n"
        "JUMPIFEQ __builtin_substr_error LF@is_less bool@true\n"

        "DEFVAR LF@start\n"
        "POPS LF@start\n"

        "LT LF@is_less LF@start int@0\n"
        "JUMPIFEQ __builtin_substr_error LF@is_less bool@true\n"

        "LT LF@is_less LF@end LF@start\n"
        "JUMPIFEQ __builtin_substr_error LF@is_less bool@true\n"

        "DEFVAR LF@str\n"
        "POPS LF@str\n"
        "DEFVAR LF@strlen\n"
        "STRLEN LF@strlen LF@str\n"

        "DEFVAR LF@is_equal\n"
        "DEFVAR LF@is_less_equal\n"
        "LT LF@is_less LF@strlen LF@start\n"
        "EQ LF@is_equal LF@strlen LF@start\n"
        "OR LF@is_less_equal LF@is_less LF@is_equal\n"
        "JUMPIFEQ __builtin_substr_error LF@is_less_equal bool@true\n"

        "LT LF@is_less LF@strlen LF@end\n"
        "JUMPIFEQ __builtin_substr_error LF@is_less bool@true\n"

        "DEFVAR LF@res\n"
        "MOVE LF@res string@\n"
        "DEFVAR LF@char\n"
        "DEFVAR LF@is_end\n"

        "LABEL __builtin_substr_loop\n"
        "EQ LF@is_end LF@start LF@end\n"
        "JUMPIFEQ __builtin_substr_end LF@is_end bool@true\n"
        "GETCHAR LF@char LF@str LF@start\n"
        "CONCAT LF@res LF@res LF@char\n"
        "ADD LF@start LF@start int@1\n"
        "JUMP __builtin_substr_loop\n"

        "LABEL __builtin_substr_end\n"
        "PUSHS LF@res\n"
        "POPFRAME\n"
        "RETURN\n"

        "LABEL __builtin_substr_error\n"
        "EXIT int@40\n"
    );
}

static void generate_builtin_ord(void) {
    printf(
        "LABEL __builtin_ord\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n"

        "DEFVAR LF@index\n"
        "POPS LF@index\n"
        "DEFVAR LF@str\n"
        "POPS LF@str\n"

        "DEFVAR LF@is_less\n"
        "LT LF@is_less LF@index int@0\n"
        "JUMPIFEQ __builtin_ord_error LF@is_less bool@true\n"

        "DEFVAR LF@strlen\n"
        "STRLEN LF@strlen LF@str\n"
        "LT LF@is_less LF@index LF@strlen\n"
        "JUMPIFNEQ __builtin_ord_error LF@is_less bool@true\n"

        "DEFVAR LF@res\n"

        "STRI2INT LF@res LF@str LF@index\n"
        "PUSHS LF@res\n"
        "POPFRAME\n"
        "RETURN\n"

        "LABEL __builtin_ord_error\n"
        "PUSHS int@-1\n"
        "POPFRAME\n"
        "RETURN\n"
    );
}

static void generate_builtin_chr(void) {
    printf(
        "LABEL __builtin_chr\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n"

        "DEFVAR LF@code\n"
        "POPS LF@code\n"

        "DEFVAR LF@res\n"

        "INT2CHAR LF@res LF@code\n"

        "PUSHS LF@res\n"

        "POPFRAME\n"
        "RETURN\n"
    );
}
