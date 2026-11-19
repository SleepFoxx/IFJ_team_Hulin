/*
 * Project: Implementation of a compiler for the IFJ26 language
 * File: builtins.c
 * Description: Implementation file for builtin functions
 * Author: [Michal Verčík] (xvercim00)
 * Date: 10.11.2026
 */

#include "builtins.h"
#include "ast.h"
#include "codegen.h"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static void generate_builtin_print(void);
static void generate_builtin_read_line(void);
static void generate_builtin_read_int(void);
static void generate_builtin_read_double(void);
static void generate_builtin_read_boolean(void);
static void generate_builtin_to_str_int(void);
static void generate_builtin_to_str_double(void);
static void generate_builtin_to_str_unit(void);
static void generate_builtin_to_str_bool(void);
static void generate_builtin_to_int(void);
static void generate_builtin_str_length(void);
static void generate_builtin_substr(void);
static void generate_builtin_ord(void);
static void generate_builtin_chr(void);
static void generate_builtin_print_call(AstNode* expr);
static void generate_builtin_to_str_call(AstNode* expr);
static void generate_builtin_floor(void);

void generate_builtin_function_definitions(void)
{
    generate_builtin_print();
    generate_builtin_read_line();
    generate_builtin_read_int();
    generate_builtin_read_double();
    generate_builtin_read_boolean();
    generate_builtin_to_str_int();
    generate_builtin_to_str_double();
    generate_builtin_to_str_unit();
    generate_builtin_to_str_bool();
    generate_builtin_to_int();
    generate_builtin_str_length();
    generate_builtin_substr();
    generate_builtin_ord();
    generate_builtin_chr();
    generate_builtin_floor();
}

bool generate_builtin_call(AstNode* expr)
{
    if (expr == NULL || expr->kind != AST_CALL)
        return false;
    const char* name = expr->call.name;
    if (strcmp(name, "print") == 0) {
        generate_builtin_print_call(expr);
        return true;
    }
    if (strcmp(name, "toStr") == 0) {
        generate_builtin_to_str_call(expr);
        return true;
    }

    if (strcmp(name, "readInt") == 0
        || strcmp(name, "readLine") == 0
        || strcmp(name, "readDouble") == 0
        || strcmp(name, "readBoolean") == 0
        || strcmp(name, "toInt") == 0
        || strcmp(name, "strLength") == 0
        || strcmp(name, "subStr") == 0
        || strcmp(name, "ord") == 0
        || strcmp(name, "chr") == 0) {

        AstNode* current_arg = expr->call.first_arg;
        while (current_arg != NULL) {
            generate_expression(current_arg);
            if (strcmp(name, "toInt") == 0 && current_arg->type == AST_TYPE_INT)
                printf("INT2FLOATS\n");
            current_arg = current_arg->next;
        }
        printf("CALL $builtin$%s\n", name);
        return true;
    }
    return false;
}

static void generate_builtin_print_call(AstNode* expr)
{
    AstNode* arg = expr->call.first_arg;
    generate_expression(arg);
    if (arg->type == AST_TYPE_UNIT) {
        printf("POPS GF@$temp_res\n");
        printf("WRITE string@()\n");
    } else {
        printf("POPS GF@$temp_res\n");
        printf("WRITE GF@$temp_res\n");
    }
    printf("PUSHS nil@nil\n");
}

static void generate_builtin_to_str_call(AstNode* expr)
{
    AstNode* arg = expr->call.first_arg;
    generate_expression(arg);
    if (arg->type == AST_TYPE_INT) {
        printf("CALL $builtin$toStrInt\n");
    } else if (arg->type == AST_TYPE_DOUBLE) {
        printf("CALL $builtin$toStrDouble\n");
    } else if (arg->type == AST_TYPE_UNIT) {
        printf("CALL $builtin$toStrUnit\n");
    } else if (arg->type == AST_TYPE_BOOL) {
        printf("CALL $builtin$toStrBool\n");
    }
}

static void generate_builtin_print(void)
{
    printf(
        "LABEL $builtin$print\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n"
        "DEFVAR LF@val\n"
        "POPS LF@val\n"
        "WRITE LF@val\n"
        "PUSHS nil@nil\n"
        "POPFRAME\n"
        "RETURN\n");
}

static void generate_builtin_read_line(void)
{
    printf(
        "LABEL $builtin$readLine\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n"
        "DEFVAR LF@val\n"
        "READ LF@val string\n"
        "DEFVAR LF@type\n"
        "TYPE LF@type LF@val\n"
        "JUMPIFEQ $builtin$readLine_empty LF@type string@nil\n"
        "PUSHS LF@val\n"
        "POPFRAME\n"
        "RETURN\n"

        "LABEL $builtin$readLine_empty\n"
        "PUSHS string@\n"
        "POPFRAME\n"
        "RETURN\n");
}

static void generate_builtin_read_int(void)
{
    printf(
        "LABEL $builtin$readInt\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n"
        "DEFVAR LF@val\n"
        "READ LF@val int\n"
        "DEFVAR LF@type\n"
        "TYPE LF@type LF@val\n"
        "JUMPIFEQ $builtin$readInt_error LF@type string@nil\n"
        "PUSHS LF@val\n"
        "POPFRAME\n"
        "RETURN\n"

        "LABEL $builtin$readInt_error\n"
        "PUSHS int@0\n"
        "POPFRAME\n"
        "RETURN\n");
}

static void generate_builtin_read_double(void)
{
    printf(
        "LABEL $builtin$readDouble\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n"
        "DEFVAR LF@val\n"
        "READ LF@val float\n"
        "DEFVAR LF@type\n"
        "TYPE LF@type LF@val\n"
        "JUMPIFEQ $builtin$readDouble_error LF@type string@nil\n"
        "PUSHS LF@val\n"
        "POPFRAME\n"
        "RETURN\n"

        "LABEL $builtin$readDouble_error\n"
        "PUSHS float@0x0p+0\n"
        "POPFRAME\n"
        "RETURN\n");
}

static void generate_builtin_read_boolean(void)
{
    printf(
        "LABEL $builtin$readBoolean\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n"
        "DEFVAR LF@val\n"
        "READ LF@val bool\n"
        "DEFVAR LF@type\n"
        "TYPE LF@type LF@val\n"
        "JUMPIFEQ $builtin$readBoolean_error LF@type string@nil\n"
        "PUSHS LF@val\n"
        "POPFRAME\n"
        "RETURN\n"

        "LABEL $builtin$readBoolean_error\n"
        "PUSHS bool@false\n"
        "POPFRAME\n"
        "RETURN\n");
}

static void generate_builtin_to_str_int(void)
{
    printf(
        "LABEL $builtin$toStrInt\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n"
        "DEFVAR LF@val\n"
        "POPS LF@val\n"
        "DEFVAR LF@res\n"
        "INT2STR LF@res LF@val\n"
        "PUSHS LF@res\n"
        "POPFRAME\n"
        "RETURN\n");
}

static void generate_builtin_to_str_double(void)
{
    printf(
        "LABEL $builtin$toStrDouble\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n"
        "DEFVAR LF@val\n"
        "POPS LF@val\n"
        "DEFVAR LF@res\n"
        "FLOAT2STR LF@res LF@val\n"
        "PUSHS LF@res\n"
        "POPFRAME\n"
        "RETURN\n");
}

static void generate_builtin_to_str_unit(void)
{
    printf(
        "LABEL $builtin$toStrUnit\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n"
        "DEFVAR LF@val\n"
        "POPS LF@val\n"
        "PUSHS string@()\n"
        "POPFRAME\n"
        "RETURN\n");
}

static void generate_builtin_to_str_bool(void)
{
    printf(
        "LABEL $builtin$toStrBool\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n"
        "DEFVAR LF@val\n"
        "POPS LF@val\n"
        "JUMPIFEQ $builtin$toStrBool_true LF@val bool@true\n"
        "PUSHS string@false\n"
        "POPFRAME\n"
        "RETURN\n"

        "LABEL $builtin$toStrBool_true\n"
        "PUSHS string@true\n"
        "POPFRAME\n"
        "RETURN\n");
}

static void generate_builtin_to_int(void)
{
    printf(
        "LABEL $builtin$toInt\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n"
        "DEFVAR LF@val\n"
        "POPS LF@val\n"
        "DEFVAR LF@res\n"
        "FLOAT2INT LF@res LF@val\n"
        "PUSHS LF@res\n"
        "POPFRAME\n"
        "RETURN\n");
}

static void generate_builtin_str_length(void)
{
    printf(
        "LABEL $builtin$strLength\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n"
        "DEFVAR LF@val\n"
        "POPS LF@val\n"
        "DEFVAR LF@res\n"
        "STRLEN LF@res LF@val\n"
        "PUSHS LF@res\n"
        "POPFRAME\n"
        "RETURN\n");
}

static void generate_builtin_substr(void)
{
    printf(
        "LABEL $builtin$subStr\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n"
        "DEFVAR LF@end\n"
        "POPS LF@end\n"

        "DEFVAR LF@is_less\n"
        "LT LF@is_less LF@end int@0\n"
        "JUMPIFEQ $builtin$subStr_error LF@is_less bool@true\n"

        "DEFVAR LF@start\n"
        "POPS LF@start\n"

        "LT LF@is_less LF@start int@0\n"
        "JUMPIFEQ $builtin$subStr_error LF@is_less bool@true\n"

        "LT LF@is_less LF@end LF@start\n"
        "JUMPIFEQ $builtin$subStr_error LF@is_less bool@true\n"

        "DEFVAR LF@str\n"
        "POPS LF@str\n"
        "DEFVAR LF@strlen\n"
        "STRLEN LF@strlen LF@str\n"

        "DEFVAR LF@is_equal\n"
        "DEFVAR LF@is_less_equal\n"
        "LT LF@is_less LF@strlen LF@start\n"
        "EQ LF@is_equal LF@strlen LF@start\n"
        "OR LF@is_less_equal LF@is_less LF@is_equal\n"
        "JUMPIFEQ $builtin$subStr_error LF@is_less_equal bool@true\n"

        "LT LF@is_less LF@strlen LF@end\n"
        "JUMPIFEQ $builtin$subStr_error LF@is_less bool@true\n"

        "DEFVAR LF@res\n"
        "MOVE LF@res string@\n"
        "DEFVAR LF@char\n"
        "DEFVAR LF@is_end\n"

        "LABEL $builtin$subStr_loop\n"
        "EQ LF@is_end LF@start LF@end\n"
        "JUMPIFEQ $builtin$subStr_end LF@is_end bool@true\n"
        "GETCHAR LF@char LF@str LF@start\n"
        "CONCAT LF@res LF@res LF@char\n"
        "ADD LF@start LF@start int@1\n"
        "JUMP $builtin$subStr_loop\n"

        "LABEL $builtin$subStr_end\n"
        "PUSHS LF@res\n"
        "POPFRAME\n"
        "RETURN\n"

        "LABEL $builtin$subStr_error\n"
        "EXIT int@40\n");
}

static void generate_builtin_ord(void)
{
    printf(
        "LABEL $builtin$ord\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n"

        "DEFVAR LF@index\n"
        "POPS LF@index\n"
        "DEFVAR LF@str\n"
        "POPS LF@str\n"

        "DEFVAR LF@is_less\n"
        "LT LF@is_less LF@index int@0\n"
        "JUMPIFEQ $builtin$ord_error LF@is_less bool@true\n"

        "DEFVAR LF@strlen\n"
        "STRLEN LF@strlen LF@str\n"
        "LT LF@is_less LF@index LF@strlen\n"
        "JUMPIFNEQ $builtin$ord_error LF@is_less bool@true\n"

        "DEFVAR LF@res\n"

        "STRI2INT LF@res LF@str LF@index\n"
        "PUSHS LF@res\n"
        "POPFRAME\n"
        "RETURN\n"

        "LABEL $builtin$ord_error\n"
        "PUSHS int@-1\n"
        "POPFRAME\n"
        "RETURN\n");
}

static void generate_builtin_chr(void)
{
    printf(
        "LABEL $builtin$chr\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n"

        "DEFVAR LF@code\n"
        "POPS LF@code\n"

        "DEFVAR LF@res\n"

        "INT2CHAR LF@res LF@code\n"

        "PUSHS LF@res\n"

        "POPFRAME\n"
        "RETURN\n");
}

static void generate_builtin_floor(void)
{
    printf(
        "LABEL $builtin$floor\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n"
        "DEFVAR LF@x\n"
        "POPS LF@x\n"
        "DEFVAR LF@i\n"
        "DEFVAR LF@i_float\n"
        "DEFVAR LF@need_corr\n"
        "FLOAT2INT LF@i LF@x\n"
        "INT2FLOAT LF@i_float LF@i\n"
        "GT LF@need_corr LF@i_float LF@x\n"
        "JUMPIFEQ $builtin$floor$no_corr LF@need_corr bool@false\n"
        "SUB LF@i LF@i int@1\n"
        "LABEL $builtin$floor$no_corr\n"
        "INT2FLOAT LF@i_float LF@i\n"
        "PUSHS LF@i_float\n"
        "POPFRAME\n"
        "RETURN\n");
}
