/*
 * Project: Implementation of a compiler for the IFJ26 language
 * File: codegen.h
 * Description: Codegen implementation file
 * Author: [Michal Verčík] (xvercim00)
 * Date: 10.11.2026
 */

#include "codegen.h"
#include "ast.h"
#include "builtins.h"
#include <stdbool.h>
#include <stdio.h>

void generate_code(AstNode* root)
{
    printf(
        ".IFJcode26\n"
        "DEFVAR GF@$temp_1\n"
        "DEFVAR GF@$temp_2\n"
        "DEFVAR GF@$temp_res\n");
    printf("JUMP $main\n");
    generate_builtin_function_definitions();
    printf(
        "LABEL $main\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n");

    printf(
        "POPFRAME\n"
        "EXIT int@0\n");
}

static void generate_op_add(AstType expression_type);
static void generate_op_sub(void);
static void generate_op_mul(void);
static void generate_op_div(AstType expression_type);
static void generate_op_lt(void);
static void generate_op_gt(void);
static void generate_op_le(void);
static void generate_op_ge(void);
static void generate_op_eq(void);
static void generate_op_neq(void);

void generate_expression(AstNode* expr)
{
    switch (expr->kind) {
    case AST_INT_LIT:
        printf("PUSHS int@%lld\n", expr->int_lit.value);
        break;
    case AST_DOUBLE_LIT:
        printf("PUSHS float@%a\n", expr->double_lit.value);
        break;
    case AST_STRING_LIT:
        printf("PUSHS string@%s\n", expr->string_lit.value);
        break;
    case AST_UNIT_LIT:
        printf("PUSHS nil@nil\n");
        break;

    case AST_BINARY:
        AstNode* left_child = expr->binary.left;
        AstNode* right_child = expr->binary.right;

        generate_expression(left_child);
        if (expr->type == AST_TYPE_DOUBLE && left_child->type == AST_TYPE_INT) {
            printf("INT2FLOATS\n");
        }
        generate_expression(right_child);
        if (expr->type == AST_TYPE_DOUBLE && right_child->type == AST_TYPE_INT) {
            printf("INT2FLOATS\n");
        }
        switch (expr->binary.op) {
        case AST_OP_ADD:
            generate_op_add(expr->type);
            break;
        case AST_OP_SUB:
            generate_op_sub();
            break;
        case AST_OP_MUL:
            generate_op_mul();
            break;
        case AST_OP_DIV:
            generate_op_div(expr->type);
            break;
        case AST_OP_LT:
            generate_op_lt();
            break;
        case AST_OP_GT:
            generate_op_gt();
            break;
        case AST_OP_LE:
            generate_op_le();
            break;
        case AST_OP_GE:
            generate_op_ge();
            break;
        case AST_OP_EQ:
            generate_op_eq();
            break;
        case AST_OP_NEQ:
            generate_op_neq();
            break;
        default:
            break;
        }
        break;
    }
}

static void generate_op_add(AstType expression_type)
{
    if (expression_type == AST_TYPE_STRING) {
        printf(
            "POPS GF@$temp_2\n"
            "POPS GF@$temp_1\n"
            "CONCAT GF@$temp_res GF@$temp_1 GF@$temp_2\n"
            "PUSHS GF@$temp_res\n");
    } else {
        printf("ADDS\n");
    }
}

static void generate_op_sub(void) { printf("SUBS\n"); }
static void generate_op_mul(void) { printf("MULS\n"); }
static void generate_op_div(AstType expression_type)
{
    if (expression_type == AST_TYPE_DOUBLE)
        printf("DIVS\n");
    else
        printf("IDIVS\n");
}

static void generate_op_lt(void) { printf("LTS\n"); }
static void generate_op_gt(void) { printf("GTS\n"); }
static void generate_op_le(void)
{
    printf("GTS\n");
    printf("NOTS\n");
}
static void generate_op_ge(void)
{
    printf("LTS\n");
    printf("NOTS\n");
}
static void generate_op_eq(void) { printf("EQS\n"); }
static void generate_op_neq(void)
{
    printf("EQS\n");
    printf("NOTS\n");
}
