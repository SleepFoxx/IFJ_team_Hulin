/*
 * Project: Implementation of a compiler for the IFJ26 language
 * File: ast.c
 * Description: ast constructors,destructor & helper
 * Author: [Ronnie Rybárik] (xrybarr00)
 * Date: 22.10.2026
 */

#include "ast.h"
#include "error.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* prints an internal error message and terminates the program */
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

/* allocates a zeroed node and sets the fields common to all kinds */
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
/* creates the root node holding the list of top-level definitions */
AstNode* create_program_node(AstNode* first_child, int line)
{
    AstNode* node = create_new_node(AST_PROGRAM, line);

    node->program.first_child = first_child;

    return node;
}

/* creates a function definition node with its parameters and body */
AstNode* create_func_node(const char* name, AstNode* first_param, AstType return_type, bool is_main, AstNode* block, int line)
{
    AstNode* node = create_new_node(AST_FUNC, line);

    node->func.name = mem_string(name);
    node->func.first_param = first_param;
    node->func.return_type = return_type;
    node->func.is_main = is_main;
    node->func.block = block;
    node->func.param_list_count = 1; // default value

    return node;
}

/* creates a function parameter node */
AstNode* create_param_node(const char* name, AstType param_type, int line)
{
    AstNode* node = create_new_node(AST_PARAM, line);

    node->param.name = mem_string(name);
    node->param.param_type = param_type;

    // Default Codegen metadata values
    node->param.local_id = -1;

    return node;
}

/* creates a block node holding a list of statements */
AstNode* create_block_node(AstNode* first_statement, int line)
{
    AstNode* node = create_new_node(AST_BLOCK, line);

    node->block.first_statement = first_statement;

    return node;
}

/* constructors for expressions */
/* creates a binary operator node */
AstNode* create_binary_node(AstOp op, AstNode* left, AstNode* right, int line)
{
    AstNode* node = create_new_node(AST_BINARY, line);

    node->binary.op = op;
    node->binary.left = left;
    node->binary.right = right;

    return node;
}

/* creates a unary operator node */
AstNode* create_unary_node(AstOp op, AstNode* operand, int line)
{
    AstNode* node = create_new_node(AST_UNARY, line);

    node->unary.op = op;
    node->unary.operand = operand;

    return node;
}

/* creates a variable reference node */
AstNode* create_var_node(const char* name, int line)
{
    AstNode* node = create_new_node(AST_VAR, line);

    node->var.name = mem_string(name);
    // Default Codegen metadata values
    node->var.local_id = -1;

    return node;
}

/* creates an integer literal node */
AstNode* create_int_lit_node(long long value, int line)
{
    AstNode* node = create_new_node(AST_INT_LIT, line);

    node->int_lit.value = value;
    node->type = AST_TYPE_INT;

    return node;
}

/* creates a double literal node */
AstNode* create_double_lit_node(double value, int line)
{
    AstNode* node = create_new_node(AST_DOUBLE_LIT, line);

    node->double_lit.value = value;
    node->type = AST_TYPE_DOUBLE;

    return node;
}

/* creates a string literal node with its own copy of the value */
AstNode* create_string_lit_node(const char* value, int line)
{
    AstNode* node = create_new_node(AST_STRING_LIT, line);

    node->string_lit.value = mem_string(value);
    node->type = AST_TYPE_STRING;

    return node;
}

/* creates a unit literal node */
AstNode* create_unit_lit_node(int line)
{
    AstNode* node = create_new_node(AST_UNIT_LIT, line);

    node->type = AST_TYPE_UNIT;

    return node;
}

/* creates a function call node with its argument list */
AstNode* create_call_node(const char* name, AstNode* first_arg, int line)
{
    AstNode* node = create_new_node(AST_CALL, line);

    node->call.name = mem_string(name);
    node->call.first_arg = first_arg;
    node->call.arg_list_count = 1; // default value

    return node;
}

/* constructors for statements */
/* creates a val / var definition node */
AstNode* create_var_def_node(const char* name, bool is_mutable, AstType declared_type, AstNode* initial_value, int line)
{
    AstNode* node = create_new_node(AST_VAR_DEF, line);

    node->var_def.name = mem_string(name);
    node->var_def.is_mutable = is_mutable;
    node->var_def.declared_type = declared_type;
    node->var_def.initial_value = initial_value;

    // Default Codegen metadata values
    node->var_def.local_id = -1;

    return node;
}

/* creates an assignment node */
AstNode* create_assign_node(const char* name, AstNode* value, int line)
{
    AstNode* node = create_new_node(AST_ASSIGN, line);

    node->assign.name = mem_string(name);
    node->assign.value = value;

    // Default Codegen metadata values
    node->assign.local_id = -1;

    return node;
}

/* creates an if node, else_branch may be NULL */
AstNode* create_if_node(AstNode* condition, AstNode* then_branch, AstNode* else_branch, int line)
{
    AstNode* node = create_new_node(AST_IF, line);

    node->if_stmt.condition = condition;
    node->if_stmt.then_branch = then_branch;
    node->if_stmt.else_branch = else_branch;

    return node;
}

/* creates a while loop node */
AstNode* create_while_node(AstNode* condition, AstNode* body, int line)
{
    AstNode* node = create_new_node(AST_WHILE, line);

    node->while_stmt.condition = condition;
    node->while_stmt.body = body;

    return node;
}

/* creates a return node, return_value may be NULL */
AstNode* create_return_node(AstNode* return_value, int line)
{
    AstNode* node = create_new_node(AST_RETURN, line);

    node->return_stmt.return_value = return_value;

    return node;
}

/* creates a boolean literal node */
AstNode* create_bool_lit_node(bool value, int line)
{
    AstNode* node = create_new_node(AST_BOOL_LIT, line);

    node->bool_lit.value = value;
    node->type = AST_TYPE_BOOL;

    return node;
}

/* creates a for loop node, step and conditions may be NULL */
AstNode* create_for_node(const char* loop_var_name, AstNode* from, AstNode* to, bool is_inclusive, AstNode* step, AstNode* conditions, AstNode* body, int line)
{
    AstNode* node = create_new_node(AST_FOR, line);

    node->for_stmt.loop_var_name = mem_string(loop_var_name);
    node->for_stmt.from = from;
    node->for_stmt.to = to;
    node->for_stmt.is_inclusive = is_inclusive;
    node->for_stmt.step = step;
    node->for_stmt.conditions = conditions;
    node->for_stmt.body = body;

    return node;
}

/* creates a member access or method call node on a receiver */
AstNode* create_member_node(AstNode* receiver, const char* member_name, AstNode* first_arg, bool has_parentheses, int line)
{
    AstNode* node = create_new_node(AST_MEMBER, line);

    node->member.receiver = receiver;
    node->member.member_name = mem_string(member_name);
    node->member.first_arg = first_arg;
    node->member.has_parentheses = has_parentheses;
    node->member.arg_list_count = has_parentheses ? 1 : 0;
    node->member.arg_list_sizes = NULL;

    return node;
}

/* helpers */
/* appends new_node to the end of a non-empty node list */
void append_node(AstNode* head, AstNode* new_node)
{
    while (head->next != NULL) {
        head = head->next;
    }
    head->next = new_node;
}

/* stores a copy of the parameter list sizes in a function node */
void ast_set_func_param_lists(AstNode* func_node, int param_list_count, const int* param_list_sizes)
{
    free(func_node->func.param_list_sizes);
    func_node->func.param_list_count = param_list_count;
    assert(param_list_count == 0 || param_list_sizes != NULL);

    if (param_list_count > 0) {
        func_node->func.param_list_sizes = malloc(param_list_count * sizeof(int));
        if (!func_node->func.param_list_sizes) {
            ast_internal_error("Memory allocation failed for function parameter list sizes.");
        }
        memcpy(func_node->func.param_list_sizes, param_list_sizes, param_list_count * sizeof(int));
    } else {
        func_node->func.param_list_sizes = NULL;
    }
}

/* marks a function as an extension method and stores its receiver */
void ast_set_func_receiver(AstNode* func_node, const char* receiver_name, AstType receiver_type)
{
    free(func_node->func.receiver_name);
    func_node->func.is_extension = true;
    func_node->func.receiver_name = mem_string(receiver_name);
    func_node->func.receiver_type = receiver_type;
}

/* stores a copy of the argument list sizes in a call node */
void ast_set_call_arg_lists(AstNode* call_node, int arg_list_count, const int* arg_list_sizes)
{
    free(call_node->call.arg_list_sizes);
    call_node->call.arg_list_count = arg_list_count;
    assert(arg_list_count == 0 || arg_list_sizes != NULL);

    if (arg_list_count > 0) {
        call_node->call.arg_list_count = arg_list_count;
        call_node->call.arg_list_sizes = malloc(arg_list_count * sizeof(int));
        if (!call_node->call.arg_list_sizes) {
            ast_internal_error("Memory allocation failed for call argument list sizes.");
        }
        memcpy(call_node->call.arg_list_sizes, arg_list_sizes, arg_list_count * sizeof(int));
    } else {
        call_node->call.arg_list_sizes = NULL;
    }
}

/* stores a copy of the argument list sizes in a member node */
void ast_set_member_arg_lists(AstNode* member_node, int arg_list_count, const int* arg_list_sizes)
{
    free(member_node->member.arg_list_sizes);
    member_node->member.arg_list_sizes = NULL;
    member_node->member.arg_list_count = arg_list_count;
    member_node->member.has_parentheses = (arg_list_count > 0);
    assert(arg_list_count == 0 || arg_list_sizes != NULL);

    if (arg_list_count > 0) {
        member_node->member.arg_list_sizes = malloc(arg_list_count * sizeof(int));
        if (!member_node->member.arg_list_sizes) {
            ast_internal_error("Memory allocation failed for member argument list sizes.");
        }
        memcpy(member_node->member.arg_list_sizes, arg_list_sizes, arg_list_count * sizeof(int));
    }
}

/* destructor */
/* recursively frees a node, its children and all following nodes in the list */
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
            free(node->func.receiver_name);
            free(node->func.param_list_sizes);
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
            free(node->call.arg_list_sizes);
            break;

        case AST_BOOL_LIT:
            break;

        case AST_FOR:
            free(node->for_stmt.loop_var_name);
            free_ast(node->for_stmt.from);
            free_ast(node->for_stmt.to);
            free_ast(node->for_stmt.step);
            free_ast(node->for_stmt.conditions);
            free_ast(node->for_stmt.body);
            break;

        case AST_MEMBER:
            free_ast(node->member.receiver);
            free(node->member.member_name);
            free_ast(node->member.first_arg);
            free(node->member.arg_list_sizes);
            break;
        }

        free(node);
        node = next;
    }
}
