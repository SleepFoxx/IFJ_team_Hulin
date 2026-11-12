/*
 * Project: Implementation of a compiler for the IFJ26 language
 * File: codegen.h
 * Description: Codegen implementation file
 * Author: [Michal Verčík] (xvercim00)
 * Date: 10.11.2026
 */

#include <stdio.h>
#include "codegen.h"
#include "ast.h"
#include "builtins.h"
#include <stdbool.h>


static void generate_user_function_definitions(AstNode* root);

void generate_code(AstNode* root) {
    (void)root;
    printf(
        ".IFJcode26\n"
        "DEFVAR GF@$temp_1\n"
        "DEFVAR GF@$temp_2\n"
        "DEFVAR GF@$temp_res\n"
    );
    printf("JUMP $main\n");
    generate_builtin_function_definitions();
    generate_user_function_definitions(root);
}

static void generate_string_lit(const char* str);
static void generate_var(AstNode *expr);
static void generate_op_add(AstType expression_type);
static void generate_op_div(AstType expression_type);
static void generate_binary_kind(AstNode *expr);
static void generate_unary_kind(AstNode *expr);
static void generate_call(AstNode* expr);
static void generate_var_def(AstNode* stmt);
static void generate_assign(AstNode* stmt);
static void generate_if_stmt(AstNode* stmt);
static void generate_while_stmt(AstNode* stmt);
static void generate_return_stmt(AstNode* stmt);
static void generate_block(AstNode* stmt);

void generate_expression(AstNode *expr) {
    switch (expr->kind) {
        case AST_INT_LIT:
            printf("PUSHS int@%lld\n", expr->int_lit.value);
            break;
        case AST_DOUBLE_LIT:
            printf("PUSHS float@%a\n", expr->double_lit.value);
            break;
        case AST_STRING_LIT:
            generate_string_lit(expr->string_lit.value);
            break;
        case AST_UNIT_LIT:
            printf("PUSHS nil@nil\n");
            break;
        case AST_VAR:
            generate_var(expr);
            break;
        case AST_BINARY:
            generate_binary_kind(expr);
            break;
        case AST_UNARY:
            generate_unary_kind(expr);
            break;
        case AST_CALL:
            generate_call(expr);
            printf("POPS GF@$temp_res\n");
            break;
        default:
            break;
    }

}

void generate_statement(AstNode *stmt) {
    if (stmt == NULL) return;
    switch (stmt->kind) {
        case AST_VAR_DEF:
            generate_var_def(stmt);
            break;
        case AST_ASSIGN:
            generate_assign(stmt);
            break;
        case AST_IF:
            generate_if_stmt(stmt);
            break;
        case AST_WHILE:
            generate_while_stmt(stmt);
            break;
        case AST_RETURN:
            generate_return_stmt(stmt);
            break;
        case AST_BLOCK:
            generate_block(stmt);
            break;
        default:
            break;
    }

}

static void print_var_name(AstNode *stmt) {
    if (stmt == NULL) return;

        bool is_global = false;
        const char* name = NULL;
        int scope_level = 0;
        int local_id = 0;

        switch (stmt->kind) {
            case AST_VAR_DEF:
                is_global = stmt->var_def.is_global;
                name = stmt->var_def.name;
                scope_level = stmt->var_def.scope_level;
                local_id = stmt->var_def.local_id;
                break;

            case AST_ASSIGN:
                is_global = stmt->assign.is_global;
                name = stmt->assign.name;
                scope_level = stmt->assign.scope_level;
                local_id = stmt->assign.local_id;
                break;

            case AST_VAR:
                is_global = stmt->var.is_global;
                name = stmt->var.name;
                scope_level = stmt->var.scope_level;
                local_id = stmt->var.local_id;
                break;

            case AST_PARAM:
                is_global = stmt->param.is_global;
                name = stmt->param.name;
                scope_level = stmt->param.scope_level;
                local_id = stmt->param.local_id;
                break;

            default:
                return;
        }
    if (is_global) {
        printf("GF@%s", name);
    } else {
        printf("LF@%s_%d_%d", name, scope_level, local_id);
    }
}

static void generate_string_lit(const char* str) {
    if (str == NULL) {
        printf("PUSHS string@\n");
        return;
    }
    printf("PUSHS string@");
    for (int i = 0; str[i] != '\0'; i++) {
        unsigned char c = (unsigned char)str[i];

        if (c <= 32 || c == 35 || c == 92) {
            printf("\\%03d", c);
        } else {
            putchar(c);
        }
    }
    printf("\n");
}

static void generate_var(AstNode* expr) {
    printf("PUSHS ");
    print_var_name(expr);
    printf("\n");
}

static void generate_binary_kind(AstNode *expr){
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
            generate_op_add(expr->type); break;
        case AST_OP_SUB:
            printf("SUBS\n"); break;
        case AST_OP_MUL:
            printf("MULS\n"); break;
        case AST_OP_DIV:
            generate_op_div(expr->type); break;
        case AST_OP_LT:
            printf("LTS\n");  break;
        case AST_OP_GT:
            printf("GTS\n");  break;
        case AST_OP_LE:
            printf("GTS\n");
            printf("NOTS\n");
            break;
        case AST_OP_GE:
            printf("LTS\n");
            printf("NOTS\n");
            break;
        case AST_OP_EQ:
            printf("EQS\n");
            break;
        case AST_OP_NEQ:
            printf("EQS\n");
            printf("NOTS\n");
            break;
        default:
            break;
    }
}

static void generate_op_add(AstType expression_type) {
    if (expression_type == AST_TYPE_STRING) {
        printf(
            "POPS GF@$temp_2\n"
            "POPS GF@$temp_1\n"
            "CONCAT GF@$temp_res GF@$temp_1 GF@$temp_2\n"
            "PUSHS GF@$temp_res\n"
        );
        } else {
            printf("ADDS\n");
        }
}

static void generate_op_div(AstType expression_type) {
    if (expression_type == AST_TYPE_DOUBLE)
        printf("DIVS\n");
    else
        printf("IDIVS\n");
}

static void generate_op_neg(AstType expression_type) {
    if (expression_type == AST_TYPE_DOUBLE) {
        printf("PUSHS float@%a\n", -1.0);
        printf("MULS\n");
    } else {
        printf("PUSHS int@-1\n");
        printf("MULS\n");
    }
}

static void generate_unary_kind(AstNode *expr){
    generate_expression(expr->unary.operand);

    switch (expr->unary.op) {
        case AST_OP_NEG:
            generate_op_neg(expr->type);
            break;
        default:
            break;
    }
}

static void generate_call(AstNode* expr) {
    AstNode* current_arg = expr->call.first_arg;
    while (current_arg != NULL) {
        generate_expression(current_arg);
        current_arg = current_arg->next;
    }
    printf("CALL $%s\n", expr->call.name);
}

static void generate_var_def(AstNode* stmt) {
    bool has_initial_val = (stmt->var_def.initial_value != NULL);

    printf("DEFVAR ");
    print_var_name(stmt);
    printf("\n");

    if (has_initial_val) {
        generate_expression(stmt->var_def.initial_value);

        printf("POPS ");
        print_var_name(stmt);
        printf("\n");
    } else {
        printf("MOVE ");
        print_var_name(stmt);
        printf(" nil@nil\n");
    }
}

static void generate_assign(AstNode* stmt) {
    generate_expression(stmt->assign.value);
    printf("POPS ");
    print_var_name(stmt);
    printf("\n");
}

static void generate_if_stmt(AstNode* stmt) {
    static int if_counter = 0;
    int current_id = if_counter++;

    generate_expression(stmt->if_stmt.condition);
    printf("PUSHS bool@false\n");
    printf("JUMPIFEQS $if_else_%d\n", current_id);

    generate_statement(stmt->if_stmt.then_branch);

    printf("JUMP $if_end_%d\n", current_id);

    printf("LABEL $if_else_%d\n", current_id);
    generate_statement(stmt->if_stmt.else_branch);

    printf("LABEL $if_end_%d\n", current_id);
}

static void generate_while_stmt(AstNode* stmt) {
    static int while_counter = 0;
    int current_id = while_counter++;

    printf("LABEL $while_start_%d\n", current_id);
    generate_expression(stmt->while_stmt.condition);
    printf("PUSHS bool@false\n");
    printf("JUMPIFEQS $while_end_%d\n", current_id);

    generate_statement(stmt->while_stmt.body);
    printf("JUMP $while_start_%d\n", current_id);

    printf("LABEL $while_end_%d\n", current_id);
}

static void generate_return_stmt(AstNode* stmt) {
    if (stmt->return_stmt.return_value != NULL) {
        generate_expression(stmt->return_stmt.return_value);
    } else {
        printf("PUSHS nil@nil\n");
    }
    printf("POPFRAME\n");
    printf("RETURN\n");
}

static void generate_block(AstNode* stmt) {
    AstNode* current_stmt = stmt->block.first_statement;
    while (current_stmt != NULL) {
        generate_statement(current_stmt);
        current_stmt = current_stmt->next;
    }
}

static void generate_parameters_reversed(AstNode* param) {
    if (param == NULL) {
        return;
    }
    generate_parameters_reversed(param->next);

    printf("DEFVAR ");
    print_var_name(param);
    printf("\n");

    printf("POPS ");
    print_var_name(param);
    printf("\n");
}

static void generate_main_func(AstNode* func_node) {
        printf("LABEL $main\n");
        printf("CREATEFRAME\n");
        printf("PUSHFRAME\n");

        if (func_node->func.block != NULL) {
            generate_statement(func_node->func.block);
        }

        printf("POPFRAME\n");
        printf("CLEARS\n");
        printf("EXIT int@0\n");
}

static void generate_func(AstNode* func_node) {
    if (func_node->func.is_main) {
        generate_main_func(func_node);
        return;
    }

    printf("LABEL $%s\n", func_node->func.name);

    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");

    generate_parameters_reversed(func_node->func.first_param);

    if (func_node->func.block != NULL) {
        generate_statement(func_node->func.block);
    }

    printf("PUSHS nil@nil\n");
    printf("POPFRAME\n");
    printf("RETURN\n");
}



static void generate_user_function_definitions(AstNode* root) {
    if (root != NULL && root->kind == AST_PROGRAM) {
        AstNode* current_child = root->program.first_child;
        while (current_child != NULL) {
            if (current_child->kind == AST_FUNC) {
                generate_func(current_child);
            }
            current_child = current_child->next;
        }
    }
}
