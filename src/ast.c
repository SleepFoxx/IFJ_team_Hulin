/*
 * Project: Implementation of a compiler for the IFJ26 language
 * File: ast.c
 * Description: ast constructors,destructor & helper
 * Author: [Ronnie Rybárik] (xrybarr00)
 * Date: 22.10.2026
 */

#include "ast.h"
#include "error.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void ast_internal_error(const char* message)
{
    fprintf(stderr, "Internal error: %s\n", message);
    exit(ERROR_INTERNAL);
}

/* strdup alternative for c17 */
static char* mem_string(const char* str)
{
    size_t len = strlen(str) + 1;
    char* copy = malloc(len);
    if (!copy) {
        ast_internal_error("Memory allocation failed for string copy.");
    }
    memcpy(copy, str, len);
    return copy;
}

AstNode* create_new_node(AstKind kind, int line)
{
    AstNode* node = calloc(1, sizeof(AstNode));
    if (!node) {
        ast_internal_error("Memory allocation failed for AST node.");
    }

    node->kind = kind;
    node->line = line;
    node->type = AST_TYPE_UNKNOWN;
    node->next = NULL;

    return node;
}

/* constructors for program structure */
AstNode* create_program_node(AstNode* first_child, int line)
{
    AstNode* node = create_new_node(AST_PROGRAM, line);

    node->program.first_child = first_child;

    return node;
}

AstNode* create_func_node(const char* name, AstNode* first_param, AstType return_type, bool is_main, AstNode* block, int line)
{
    AstNode* node = create_new_node(AST_FUNC, line);

    node->func.name = mem_string(name);
    node->func.first_param = first_param;
    node->func.return_type = return_type;
    node->func.is_main = is_main;
    node->func.block = block;

    return node;
}

AstNode* create_param_node(const char* name, AstType param_type, int line)
{
    AstNode* node = create_new_node(AST_PARAM, line);

    node->param.name = mem_string(name);
    node->param.param_type = param_type;

    // Default Codegen metadata values
    node->param.is_global = false;
    node->param.local_id = -1;
    node->param.scope_level = 0;

    return node;
}

AstNode* create_block_node(AstNode* first_statement, int line)
{
    AstNode* node = create_new_node(AST_BLOCK, line);

    node->block.first_statement = first_statement;

    return node;
}

/* constructors for expressions */
AstNode* create_binary_node(AstOp op, AstNode* left, AstNode* right, int line)
{
    AstNode* node = create_new_node(AST_BINARY, line);

    node->binary.op = op;
    node->binary.left = left;
    node->binary.right = right;

    return node;
}

AstNode* create_unary_node(AstOp op, AstNode* operand, int line)
{
    AstNode* node = create_new_node(AST_UNARY, line);

    node->unary.op = op;
    node->unary.operand = operand;

    return node;
}

AstNode* create_var_node(const char* name, int line)
{
    AstNode* node = create_new_node(AST_VAR, line);

    node->var.name = mem_string(name);
    // Default Codegen metadata values
    node->var.is_global = false;
    node->var.local_id = -1;
    node->var.scope_level = 0;

    return node;
}

AstNode* create_int_lit_node(long long value, int line)
{
    AstNode* node = create_new_node(AST_INT_LIT, line);

    node->int_lit.value = value;
    node->type = AST_TYPE_INT;

    return node;
}

AstNode* create_double_lit_node(double value, int line)
{
    AstNode* node = create_new_node(AST_DOUBLE_LIT, line);

    node->double_lit.value = value;
    node->type = AST_TYPE_DOUBLE;

    return node;
}

AstNode* create_string_lit_node(const char* value, int line)
{
    AstNode* node = create_new_node(AST_STRING_LIT, line);

    node->string_lit.value = mem_string(value);
    node->type = AST_TYPE_STRING;

    return node;
}

AstNode* create_unit_lit_node(int line)
{
    AstNode* node = create_new_node(AST_UNIT_LIT, line);

    node->type = AST_TYPE_UNIT;

    return node;
}

AstNode* create_call_node(const char* name, AstNode* first_arg, int line)
{
    AstNode* node = create_new_node(AST_CALL, line);

    node->call.name = mem_string(name);
    node->call.first_arg = first_arg;

    return node;
}

/* constructors for statements */
AstNode* create_var_def_node(const char* name, bool is_mutable, AstType declared_type, AstNode* initial_value, int line)
{
    AstNode* node = create_new_node(AST_VAR_DEF, line);

    node->var_def.name = mem_string(name);
    node->var_def.is_mutable = is_mutable;
    node->var_def.declared_type = declared_type;
    node->var_def.initial_value = initial_value;

    // Default Codegen metadata values
    node->var_def.is_global = false;
    node->var_def.local_id = -1;
    node->var_def.scope_level = 0;

    return node;
}

AstNode* create_assign_node(const char* name, AstNode* value, int line)
{
    AstNode* node = create_new_node(AST_ASSIGN, line);

    node->assign.name = mem_string(name);
    node->assign.value = value;

    // Default Codegen metadata values
    node->assign.is_global = false;
    node->assign.local_id = -1;
    node->assign.scope_level = 0;

    return node;
}

AstNode* create_if_node(AstNode* condition, AstNode* then_branch, AstNode* else_branch, int line)
{
    AstNode* node = create_new_node(AST_IF, line);

    node->if_stmt.condition = condition;
    node->if_stmt.then_branch = then_branch;
    node->if_stmt.else_branch = else_branch;

    return node;
}

AstNode* create_while_node(AstNode* condition, AstNode* body, int line)
{
    AstNode* node = create_new_node(AST_WHILE, line);

    node->while_stmt.condition = condition;
    node->while_stmt.body = body;

    return node;
}

AstNode* create_return_node(AstNode* return_value, int line)
{
    AstNode* node = create_new_node(AST_RETURN, line);

    node->return_stmt.return_value = return_value;

    return node;
}

/* helper */
void append_node(AstNode* head, AstNode* new_node)
{
    while (head->next != NULL) {
        head = head->next;
    }
    head->next = new_node;
}

/* destructor */
void free_ast(AstNode* node)
{
    while (node != NULL) {

        AstNode* next = node->next;

        switch (node->kind) {
        case AST_PROGRAM:
            free_ast(node->program.first_child);
            break;

        case AST_FUNC:
            free(node->func.name);
            free_ast(node->func.first_param);
            free_ast(node->func.block);
            break;

        case AST_PARAM:
            free(node->param.name);
            break;

        case AST_BLOCK:
            free_ast(node->block.first_statement);
            break;

        case AST_VAR_DEF:
            free(node->var_def.name);
            free_ast(node->var_def.initial_value);
            break;

        case AST_ASSIGN:
            free(node->assign.name);
            free_ast(node->assign.value);
            break;

        case AST_IF:
            free_ast(node->if_stmt.condition);
            free_ast(node->if_stmt.then_branch);
            free_ast(node->if_stmt.else_branch);
            break;

        case AST_WHILE:
            free_ast(node->while_stmt.condition);
            free_ast(node->while_stmt.body);
            break;

        case AST_RETURN:
            free_ast(node->return_stmt.return_value);
            break;

        case AST_INT_LIT:
            break;

        case AST_DOUBLE_LIT:
            break;

        case AST_STRING_LIT:
            free(node->string_lit.value);
            break;

        case AST_UNIT_LIT:
            break;

        case AST_VAR:
            free(node->var.name);
            break;

        case AST_UNARY:
            free_ast(node->unary.operand);
            break;

        case AST_BINARY:
            free_ast(node->binary.left);
            free_ast(node->binary.right);
            break;

        case AST_CALL:
            free(node->call.name);
            free_ast(node->call.first_arg);
            break;
        }

        free(node);
        node = next;
    }
}
