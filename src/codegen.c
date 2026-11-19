/*
 * Project: Implementation of a compiler for the IFJ26 language
 * File: codegen.c
 * Description: Codegen implementation file
 * Author: [Michal Verčík] (xvercim00)
 * Date: 10.11.2026
 */

#include "codegen.h"
#include "ast.h"
#include "builtins.h"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static void generate_user_function_definitions(AstNode* root);

static AstNode* program_root = NULL;
static AstNode* current_func_node = NULL;

void generate_code(AstNode* root)
{
    program_root = root;
    printf(
        ".IFJcode26\n"
        "DEFVAR GF@$temp_1\n"
        "DEFVAR GF@$temp_2\n"
        "DEFVAR GF@$temp_res\n");
    printf("JUMP $main\n");
    generate_builtin_function_definitions();
    generate_user_function_definitions(root);
}

static void generate_string_lit(const char* str);
static void generate_var(AstNode* expr);
static void generate_op_add(AstType expression_type);
static void generate_op_div(AstType expression_type);
static void generate_binary_kind(AstNode* expr);
static void generate_unary_kind(AstNode* expr);
static void generate_call(AstNode* expr);
static void generate_var_def(AstNode* stmt);
static void generate_assign(AstNode* stmt);
static void generate_if_stmt(AstNode* stmt, bool returns_value);
static void generate_while_stmt(AstNode* stmt);
static void generate_return_stmt(AstNode* stmt);
static void generate_block(AstNode* stmt, bool returns_value, AstType target_type);
static void print_bool_lit_value(AstNode* expr);
static void generate_op_and(AstNode* left_child, AstNode* right_child, int id);
static void generate_op_or(AstNode* left_child, AstNode* right_child, int id);
static void generate_for_stmt(AstNode* stmt);
static void generate_member(AstNode* expr);

static void generate_op_le_ge(const char* strict_op)
{
    printf(
        "POPS GF@$temp_2\n"
        "POPS GF@$temp_1\n"
        "PUSHS GF@$temp_1\n"
        "PUSHS GF@$temp_2\n"
        "%s\n"
        "PUSHS GF@$temp_1\n"
        "PUSHS GF@$temp_2\n"
        "EQS\n"
        "ORS\n",
        strict_op);
}

void generate_expression(AstNode* expr)
{
    if (expr == NULL)
        return;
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
    case AST_BOOL_LIT:
        printf("PUSHS bool@");
        print_bool_lit_value(expr);
        printf("\n");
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
        break;
    case AST_BLOCK:
        generate_block(expr, true, expr->type);
        break;
    case AST_IF:
        generate_if_stmt(expr, true);
        break;
    case AST_MEMBER:
        generate_member(expr);
        break;
    default:
        break;
    }
}

void generate_statement(AstNode* stmt)
{
    if (stmt == NULL)
        return;
    switch (stmt->kind) {
    case AST_VAR_DEF:
        generate_var_def(stmt);
        break;
    case AST_ASSIGN:
        generate_assign(stmt);
        break;
    case AST_IF:
        generate_if_stmt(stmt, false);
        break;
    case AST_WHILE:
        generate_while_stmt(stmt);
        break;
    case AST_RETURN:
        generate_return_stmt(stmt);
        break;
    case AST_BLOCK:
        generate_block(stmt, false, stmt->type);
        break;
    case AST_FOR:
        generate_for_stmt(stmt);
        break;
    default:
        generate_expression(stmt);
        printf("POPS GF@$temp_res\n");
        break;
    }
}

static void print_var_name(AstNode* stmt)
{
    if (stmt == NULL)
        return;

    const char* name = NULL;
    int local_id = 0;

    switch (stmt->kind) {
    case AST_VAR_DEF:
        name = stmt->var_def.name;
        local_id = stmt->var_def.local_id;
        break;

    case AST_ASSIGN:
        name = stmt->assign.name;
        local_id = stmt->assign.local_id;
        break;

    case AST_VAR:
        name = stmt->var.name;
        local_id = stmt->var.local_id;
        break;

    case AST_PARAM:
        name = stmt->param.name;
        local_id = stmt->param.local_id;
        break;
    case AST_FOR:
        name = stmt->for_stmt.loop_var_name;
        local_id = stmt->for_stmt.local_id;
        break;
    default:
        return;
    }
    printf("LF@%s_%d", name, local_id);
}

static void generate_string_lit(const char* str)
{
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

static void generate_var(AstNode* expr)
{
    printf("PUSHS ");
    print_var_name(expr);
    printf("\n");
}

static void generate_binary_kind(AstNode* expr)
{
    static int and_or_counter = 0;
    AstNode* left_child = expr->binary.left;
    AstNode* right_child = expr->binary.right;

    if (expr->binary.op == AST_OP_AND) {
        generate_op_and(left_child, right_child, and_or_counter++);
        return;
    }

    if (expr->binary.op == AST_OP_OR) {
        generate_op_or(left_child, right_child, and_or_counter++);
        return;
    }

    generate_expression(left_child);
    if (left_child->type == AST_TYPE_INT && right_child->type == AST_TYPE_DOUBLE) {
        printf("INT2FLOATS\n");
    }

    generate_expression(right_child);
    if (right_child->type == AST_TYPE_INT && left_child->type == AST_TYPE_DOUBLE) {
        printf("INT2FLOATS\n");
    }

    switch (expr->binary.op) {
    case AST_OP_ADD:
        generate_op_add(expr->type);
        break;
    case AST_OP_SUB:
        printf("SUBS\n");
        break;
    case AST_OP_MUL:
        printf("MULS\n");
        break;
    case AST_OP_DIV:
        generate_op_div(expr->type);
        break;
    case AST_OP_LT:
        printf("LTS\n");
        break;
    case AST_OP_GT:
        printf("GTS\n");
        break;
    case AST_OP_LE:
        generate_op_le_ge("LTS");
        break;
    case AST_OP_GE:
        generate_op_le_ge("GTS");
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

static void generate_op_div(AstType expression_type)
{
    if (expression_type == AST_TYPE_DOUBLE)
        printf("DIVS\n");
    else
        printf("IDIVS\n");
}

static void generate_op_neg(AstType expression_type)
{
    if (expression_type == AST_TYPE_DOUBLE) {
        printf("PUSHS float@%a\n", -1.0);
        printf("MULS\n");
    } else {
        printf("PUSHS int@-1\n");
        printf("MULS\n");
    }
}

static void generate_unary_kind(AstNode* expr)
{
    generate_expression(expr->unary.operand);

    switch (expr->unary.op) {
    case AST_OP_NEG:
        generate_op_neg(expr->type);
        break;
    case AST_OP_NOT:
        printf("NOTS\n");
        break;
    default:
        break;
    }
}

static AstNode* get_function_first_parameter(AstNode* expr)
{
    if (program_root != NULL && program_root->kind == AST_PROGRAM) {
        AstNode* child = program_root->program.first_child;
        while (child != NULL) {
            bool is_called_function = (child->kind == AST_FUNC && !child->func.is_main && !child->func.is_extension && strcmp(child->func.name, expr->call.name) == 0);
            if (is_called_function) {
                return child->func.first_param;
            }
            child = child->next;
        }
    }
    return NULL;
}

static void check_convert_int_to_double(AstType target_type, AstType expr_type)
{
    if (target_type == AST_TYPE_DOUBLE && expr_type == AST_TYPE_INT) {
        printf("INT2FLOATS\n");
    }
}

static void generate_call(AstNode* expr)
{
    if (generate_builtin_call(expr) == true) {
        return;
    }
    AstNode* param = get_function_first_parameter(expr);
    AstNode* current_arg = expr->call.first_arg;
    while (current_arg != NULL) {
        generate_expression(current_arg);
        if (param != NULL) {
            AstType param_type = param->param.param_type;
            check_convert_int_to_double(param_type, current_arg->type);
            param = param->next;
        }
        current_arg = current_arg->next;
    }
    printf("CALL $fn$%s\n", expr->call.name);
}

static void generate_var_def(AstNode* stmt)
{
    bool has_initial_val = (stmt->var_def.initial_value != NULL);

    if (has_initial_val) {
        generate_expression(stmt->var_def.initial_value);
        AstType target_type = stmt->var_def.declared_type;
        if (target_type == AST_TYPE_UNKNOWN) {
            target_type = stmt->type;
        }
        check_convert_int_to_double(target_type, stmt->var_def.initial_value->type);
        printf("POPS ");
        print_var_name(stmt);
        printf("\n");
    } else {
        printf("MOVE ");
        print_var_name(stmt);
        printf(" nil@nil\n");
    }
}

static void generate_assign(AstNode* stmt)
{
    generate_expression(stmt->assign.value);
    check_convert_int_to_double(stmt->type, stmt->assign.value->type);
    printf("POPS ");
    print_var_name(stmt);
    printf("\n");
}

static void generate_if_stmt(AstNode* stmt, bool returns_value)
{
    static int if_counter = 0;
    int current_id = if_counter++;

    generate_expression(stmt->if_stmt.condition);
    printf("PUSHS bool@false\n");
    printf("JUMPIFEQS $if_else_%d\n", current_id);

    generate_block(stmt->if_stmt.then_branch, returns_value, stmt->type);

    printf("JUMP $if_end_%d\n", current_id);

    printf("LABEL $if_else_%d\n", current_id);
    generate_block(stmt->if_stmt.else_branch, returns_value, stmt->type);

    printf("LABEL $if_end_%d\n", current_id);
}

static void generate_while_stmt(AstNode* stmt)
{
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

static const char* ast_type_to_string(AstType type)
{
    switch (type) {
    case AST_TYPE_INT:
        return "Int";
    case AST_TYPE_DOUBLE:
        return "Double";
    case AST_TYPE_STRING:
        return "String";
    case AST_TYPE_BOOL:
        return "Bool";
    case AST_TYPE_UNIT:
        return "Unit";
    default:
        return "Unknown";
    }
}

static void generate_return_stmt(AstNode* stmt)
{
    if (current_func_node != NULL && current_func_node->func.is_main) {
        if (stmt->return_stmt.return_value != NULL) {
            generate_expression(stmt->return_stmt.return_value);
            printf("POPS GF@$temp_res\n");
        }
        printf("JUMP $main$end\n");
        return;
    }

    if (stmt->return_stmt.return_value != NULL) {
        generate_expression(stmt->return_stmt.return_value);
        if (current_func_node->func.return_type == AST_TYPE_UNIT) {
            printf("POPS GF@$temp_res\n");
            printf("PUSHS nil@nil\n");
        } else {
            AstNode* return_value = stmt->return_stmt.return_value;
            check_convert_int_to_double(current_func_node->func.return_type, return_value->type);
        }
    } else {
        printf("PUSHS nil@nil\n");
    }
    if (current_func_node->func.is_extension) {
        const char* type_str = ast_type_to_string(current_func_node->func.receiver_type);
        printf("JUMP $ext$%s_%s_$end\n", type_str, current_func_node->func.name);
    } else {
        printf("JUMP $fn$%s_$end\n", current_func_node->func.name);
    }
}

static void generate_all_var_declarations(AstNode* node)
{
    if (node == NULL)
        return;

    switch (node->kind) {
    case AST_VAR_DEF:
        printf("DEFVAR ");
        print_var_name(node);
        printf("\n");
        generate_all_var_declarations(node->var_def.initial_value);
        break;
    case AST_ASSIGN:
        generate_all_var_declarations(node->assign.value);
        break;
    case AST_RETURN:
        generate_all_var_declarations(node->return_stmt.return_value);
        break;
    case AST_BLOCK:
        for (AstNode* s = node->block.first_statement; s != NULL; s = s->next) {
            generate_all_var_declarations(s);
        }
        break;
    case AST_IF:
        generate_all_var_declarations(node->if_stmt.then_branch);
        generate_all_var_declarations(node->if_stmt.else_branch);
        break;
    case AST_WHILE:
        generate_all_var_declarations(node->while_stmt.body);
        break;
    case AST_FOR:
        printf("DEFVAR ");
        print_var_name(node);
        printf("\n");
        printf("DEFVAR LF@$for_limit_%d\n", node->for_stmt.limit_id);
        printf("DEFVAR LF@$for_step_%d\n", node->for_stmt.step_id);
        generate_all_var_declarations(node->for_stmt.body);
        break;
    case AST_MEMBER:
        generate_all_var_declarations(node->member.receiver);
        break;
    default:
        break;
    }
}

static bool is_value_expression(AstNode* stmt)
{
    if (stmt == NULL)
        return false;

    if (stmt->kind == AST_VAR_DEF
        || stmt->kind == AST_ASSIGN
        || stmt->kind == AST_WHILE
        || stmt->kind == AST_FOR
        || stmt->kind == AST_RETURN) {
        return false;
    }

    if (stmt->kind == AST_IF && (stmt->if_stmt.else_branch == NULL || stmt->type == AST_TYPE_UNIT)) {
        return false;
    }

    return true;
}

static void generate_block(AstNode* stmt, bool returns_value, AstType target_type)
{
    if (stmt == NULL) {
        if (returns_value)
            printf("PUSHS nil@nil\n");
        return;
    }

    if (stmt->kind != AST_BLOCK) {
        if (returns_value) {
            generate_expression(stmt);
            check_convert_int_to_double(target_type, stmt->type);
        } else {
            generate_statement(stmt);
        }
        return;
    }

    AstNode* current = stmt->block.first_statement;
    if (current == NULL && returns_value) {
        printf("PUSHS nil@nil\n");
        return;
    }

    while (current != NULL) {
        bool is_last = (current->next == NULL);

        if (returns_value && is_last && is_value_expression(current)) {
            generate_expression(current);
            check_convert_int_to_double(target_type, current->type);
        } else {
            generate_statement(current);
        }
        current = current->next;
    }
}

static void generate_parameters_reversed(AstNode* param)
{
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

static void generate_main_func(AstNode* func_node)
{
    printf("LABEL $main\n");
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");

    generate_all_var_declarations(func_node->func.block);

    if (func_node->func.block != NULL) {
        generate_statement(func_node->func.block);
    }

    printf("LABEL $main$end\n");
    printf("POPFRAME\n");
    printf("CLEARS\n");
    printf("EXIT int@0\n");
}

static void generate_func(AstNode* func_node)
{
    current_func_node = func_node;
    if (func_node->func.is_main) {
        generate_main_func(func_node);
        return;
    }

    if (func_node->func.is_extension) {
        const char* type_str = ast_type_to_string(func_node->func.receiver_type);
        printf("LABEL $ext$%s_%s\n", type_str, func_node->func.name);
    } else {
        printf("LABEL $fn$%s\n", func_node->func.name);
    }
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");

    generate_parameters_reversed(func_node->func.first_param);
    generate_all_var_declarations(func_node->func.block);

    if (func_node->func.block != NULL) {
        bool returns_value = (func_node->func.return_type != AST_TYPE_UNIT);
        generate_block(func_node->func.block, returns_value, func_node->func.return_type);
    }

    if (current_func_node->func.return_type == AST_TYPE_UNIT) {
        printf("PUSHS nil@nil\n");
    }

    if (func_node->func.is_extension) {
        const char* type_str = ast_type_to_string(func_node->func.receiver_type);
        printf("LABEL $ext$%s_%s_$end\n", type_str, func_node->func.name);
    } else {
        printf("LABEL $fn$%s_$end\n", current_func_node->func.name);
    }
    printf("POPFRAME\n");
    printf("RETURN\n");

    current_func_node = NULL;
}

static void generate_user_function_definitions(AstNode* root)
{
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

static void print_bool_lit_value(AstNode* expr)
{
    if (expr->bool_lit.value == true) {
        printf("true");
    } else {
        printf("false");
    }
}

static void generate_op_and(AstNode* left_child, AstNode* right_child, int id)
{
    generate_expression(left_child);
    printf("PUSHS bool@false\n");
    printf("JUMPIFEQS $and_false_%d\n", id);

    generate_expression(right_child);
    printf("JUMP $and_end_%d\n", id);

    printf("LABEL $and_false_%d\n", id);
    printf("PUSHS bool@false\n");
    printf("LABEL $and_end_%d\n", id);
}

static void generate_op_or(AstNode* left_child, AstNode* right_child, int id)
{
    generate_expression(left_child);
    printf("PUSHS bool@true\n");
    printf("JUMPIFEQS $or_true_%d\n", id);

    generate_expression(right_child);
    printf("JUMP $or_end_%d\n", id);

    printf("LABEL $or_true_%d\n", id);
    printf("PUSHS bool@true\n");
    printf("LABEL $or_end_%d\n", id);
}

static void generate_for_init(AstNode* stmt, int id)
{
    int limit_id = stmt->for_stmt.limit_id;
    int step_id = stmt->for_stmt.step_id;

    generate_expression(stmt->for_stmt.from);
    printf("POPS ");
    print_var_name(stmt);
    printf("\n");

    generate_expression(stmt->for_stmt.to);
    printf("POPS LF@$for_limit_%d\n", limit_id);

    if (stmt->for_stmt.step != NULL) {
        generate_expression(stmt->for_stmt.step);
        printf("POPS LF@$for_step_%d\n", step_id);
    } else {
        printf("MOVE LF@$for_step_%d int@1\n", step_id);
    }

    printf("JUMPIFEQ $for_zero_step_%d LF@$for_step_%d int@0\n", id, step_id);
    printf("JUMP $for_start_%d\n", id);
    printf("LABEL $for_zero_step_%d\n", id);
    printf("EXIT int@40\n");
}

static void generate_for_bound_check(AstNode* stmt, int id)
{
    int limit_id = stmt->for_stmt.limit_id;
    int step_id = stmt->for_stmt.step_id;

    printf("LT GF@$temp_1 LF@$for_step_%d int@0\n", step_id);
    printf("JUMPIFEQ $for_neg_step_%d GF@$temp_1 bool@true\n", id);

    printf("PUSHS ");
    print_var_name(stmt);
    printf("\n");
    printf("PUSHS LF@$for_limit_%d\n", limit_id);
    if (stmt->for_stmt.is_inclusive) {
        printf("GTS\n");
        printf("PUSHS bool@true\n");
    } else {
        printf("LTS\n");
        printf("PUSHS bool@false\n");
    }
    printf("JUMPIFEQS $for_end_%d\n", id);
    printf("JUMP $for_guards_%d\n", id);

    printf("LABEL $for_neg_step_%d\n", id);
    printf("PUSHS ");
    print_var_name(stmt);
    printf("\n");
    printf("PUSHS LF@$for_limit_%d\n", limit_id);
    if (stmt->for_stmt.is_inclusive) {
        printf("LTS\n");
        printf("PUSHS bool@true\n");
    } else {
        printf("GTS\n");
        printf("PUSHS bool@false\n");
    }
    printf("JUMPIFEQS $for_end_%d\n", id);
}

static void generate_for_guards(AstNode* stmt, int id)
{
    printf("LABEL $for_guards_%d\n", id);
    AstNode* cond = stmt->for_stmt.conditions;
    while (cond != NULL) {
        generate_expression(cond);
        printf("PUSHS bool@false\n");
        printf("JUMPIFEQS $for_step_%d\n", id);
        cond = cond->next;
    }
}

static void generate_for_step_update(AstNode* stmt, int id)
{
    int step_id = stmt->for_stmt.step_id;

    printf("LABEL $for_step_%d\n", id);
    printf("ADD ");
    print_var_name(stmt);
    printf(" ");
    print_var_name(stmt);
    printf(" LF@$for_step_%d\n", step_id);
    printf("JUMP $for_start_%d\n", id);
}

static void generate_for_stmt(AstNode* stmt)
{
    static int for_counter = 0;
    int current_id = for_counter++;

    generate_for_init(stmt, current_id);

    printf("LABEL $for_start_%d\n", current_id);
    generate_for_bound_check(stmt, current_id);
    generate_for_guards(stmt, current_id);

    generate_statement(stmt->for_stmt.body);

    generate_for_step_update(stmt, current_id);
    printf("LABEL $for_end_%d\n", current_id);
}

static bool generate_builtin_member(AstNode* expr)
{
    AstNode* receiver = expr->member.receiver;
    const char* name = expr->member.member_name;
    bool has_paren = expr->member.has_parentheses;

    if (strcmp(name, "length") == 0) {
        if (has_paren || receiver->type != AST_TYPE_STRING)
            return false;
        generate_expression(receiver);
        printf("CALL $builtin$strLength\n");
        return true;
    } else if (strcmp(name, "toInt") == 0) {
        if (has_paren)
            return false;
        if (receiver->type == AST_TYPE_DOUBLE) {
            generate_expression(receiver);
            printf("FLOAT2INTS\n");
            return true;
        } else if (receiver->type == AST_TYPE_INT) {
            generate_expression(receiver);
            return true;
        }
        return false;
    } else if (strcmp(name, "floor") == 0) {
        if (has_paren || receiver->type != AST_TYPE_DOUBLE)
            return false;
        generate_expression(receiver);
        printf("CALL $builtin$floor\n");
        return true;
    } else if (strcmp(name, "toString") == 0) {
        if (has_paren)
            return false;
        generate_expression(receiver);
        switch (receiver->type) {
        case AST_TYPE_INT:
            printf("CALL $builtin$toStrInt\n");
            break;
        case AST_TYPE_DOUBLE:
            printf("CALL $builtin$toStrDouble\n");
            break;
        case AST_TYPE_BOOL:
            printf("CALL $builtin$toStrBool\n");
            break;
        case AST_TYPE_STRING:
            break;
        case AST_TYPE_UNIT:
            printf("CALL $builtin$toStrUnit\n");
            break;
        default:
            break;
        }
        return true;
    }
    return false;
}

static AstNode* get_extension_node(const char* func_name, AstType receiver_type)
{
    if (program_root != NULL && program_root->kind == AST_PROGRAM) {
        AstNode* child = program_root->program.first_child;
        while (child != NULL) {
            bool is_match = (child->kind == AST_FUNC && !child->func.is_main && child->func.is_extension && child->func.receiver_type == receiver_type && strcmp(child->func.name, func_name) == 0);
            if (is_match) {
                return child;
            }
            child = child->next;
        }
    }
    return NULL;
}

static void generate_extension_member(AstNode* expr)
{
    AstNode* receiver = expr->member.receiver;
    const char* name = expr->member.member_name;
    bool has_parentheses = expr->member.has_parentheses;
    const char* type_str = ast_type_to_string(receiver->type);

    AstNode* func_node = get_extension_node(name, receiver->type);

    generate_expression(receiver);
    AstNode* param = (func_node != NULL) ? func_node->func.first_param : NULL;
    if (param != NULL) {
        check_convert_int_to_double(param->param.param_type, receiver->type);
        param = param->next;
    }

    if (has_parentheses) {
        AstNode* current_arg = expr->member.first_arg;
        while (current_arg != NULL) {
            generate_expression(current_arg);
            if (param != NULL) {
                check_convert_int_to_double(param->param.param_type, current_arg->type);
                param = param->next;
            }
            current_arg = current_arg->next;
        }
    }
    printf("CALL $ext$%s_%s\n", type_str, name);
}

static void generate_member(AstNode* expr)
{
    if (generate_builtin_member(expr)) {
        return;
    }
    generate_extension_member(expr);
}
