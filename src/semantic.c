/*
 * Project: Implementation of a compiler for the IFJ26 language
 * File: semantic.c
 * Description: Semantic analysis implementation file
 * Author: [Martin Synák] (xsynakm00)
 * Date: 08.11.2026
 */

#include <stdlib.h>

#include "ast.h"
#include "error.h"
#include "symtable.h"

int semantic_analysis(AstNode* node, symtable_t* symtable)
{
    if (node == NULL) {
        return 0;
    }
    int error = 0;

    /*
        AI prompt: Make switch case structure for every ASTKind, no logic inside
    */
    switch (node->kind) {
    case AST_PROGRAM: {
        AstNode* child = node->program.first_child;
        // First pass: insert function definitions into the symbol table
        while (child != NULL) {
            if (child->kind == AST_FUNC) {
                SymbolTableEntry func_entry = { 0 };
                func_entry.name = child->func.name;
                func_entry.type = child->func.return_type;
                func_entry.kind = KIND_FUNCTION;
                func_entry.mutability = IMMUTABLE;
                func_entry.is_defined = true;

                AstNode* param_cnt = child->func.first_param;
                int acc = 0;
                while (param_cnt != NULL) {
                    acc++;
                    param_cnt = param_cnt->next;
                }
                func_entry.param_count = acc;

                error = symtable_insert(symtable, child->func.name, func_entry);
                if (error != 0) {
                    return error;
                }
            }
            child = child->next;
        }

        // Second pass: do semantic analysis on everything
        child = node->program.first_child;
        while (child != NULL) {
            error = semantic_analysis(child, symtable);
            if (error != 0) {
                return error;
            }
            child = child->next;
        }
    } break;
    case AST_BLOCK:
        if (!scope_push(symtable)) {
            return ERROR_INTERNAL;
        }
        AstNode* statement = node->block.first_statement;
        while (statement != NULL) {
            error = semantic_analysis(statement, symtable);
            if (error != 0) {
                return error;
            }
            statement = statement->next;
        }
        break;
    case AST_FUNC: {

        if (!scope_push(symtable)) {
            return ERROR_INTERNAL;
        }

        // Helper entry for AST_RETURN
        SymbolTableEntry func_ret_type = { 0 };
        func_ret_type.type = node->func.return_type;
        error = symtable_insert(symtable, "%return", func_ret_type);
        if (error != 0) {
            return error;
        }

        // Insert function parameters into the symbol table
        AstNode* param = node->func.first_param;
        while (param != NULL) {
            error = semantic_analysis(param, symtable);
            if (error != 0) {
                return error;
            }
            param = param->next;
        }

        if (node->func.block != NULL) {
            error = semantic_analysis(node->func.block, symtable);
            if (error != 0) {
                return error;
            }
        }

        if (!scope_pop(symtable)) {
            return ERROR_INTERNAL;
        }
    } break;
    case AST_PARAM: {

        SymbolTableEntry param_entry = { 0 };

        param_entry.name = node->param.name;
        param_entry.type = node->param.param_type;
        param_entry.kind = KIND_PARAMETER;
        param_entry.mutability = IMMUTABLE;
        param_entry.is_defined = true;

        error = symtable_insert(symtable, node->param.name, param_entry);
        if (error != 0) {
            return error;
        }
    } break;
    case AST_VAR_DEF: {

        SymbolTableEntry variable_def = { 0 };

        variable_def.name = node->var_def.name;
        variable_def.kind = KIND_VARIABLE;
        variable_def.mutability = node->var_def.is_mutable;

        // If there is an initial value analyze it
        if (node->var_def.initial_value != NULL) {
            error = semantic_analysis(node->var_def.initial_value, symtable);
            if (error != 0) {
                return error;
            }

            AstType expr_type = node->var_def.initial_value->type;

            // If the variable has a declared type, check if it matches the initial value's type
            if (node->var_def.declared_type != AST_TYPE_UNKNOWN) {
                if (node->var_def.declared_type != expr_type) {
                    return ERROR_TYPE_SEMANTIC;
                }
                variable_def.type = node->var_def.declared_type;
            } else {
                variable_def.type = expr_type;
            }
            variable_def.is_defined = true;
        } else {
            if (node->var_def.declared_type == AST_TYPE_UNKNOWN) {
                return ERROR_TYPE_SEMANTIC;
            }
            variable_def.type = node->var_def.declared_type;
            variable_def.is_defined = false;
        }

        error = symtable_insert(symtable, node->var_def.name, variable_def);
        if (error != 0) {
            return error;
        }
    } break;
    case AST_ASSIGN: {

        SymbolTableEntry* entry = symtable_lookup(symtable, node->assign.name);
        if (entry == NULL) {
            return ERROR_UNDEFINED_SEMANTIC;
        }
        if (entry->mutability == IMMUTABLE) {
            return ERROR_WRITE_SEMANTIC;
        }

        error = semantic_analysis(node->assign.value, symtable);
        if (error != 0) {
            return error;
        }
        if (entry->type != node->assign.value->type) {
            return ERROR_TYPE_SEMANTIC;
        }

        entry->is_defined = true;
    } break;
    case AST_IF:
        error = semantic_analysis(node->if_stmt.condition, symtable);
        if (error != 0) {
            return error;
        }
        if (node->if_stmt.condition->type != AST_TYPE_BOOL) {
            return ERROR_TYPE_SEMANTIC;
        }
        error = semantic_analysis(node->if_stmt.then_branch, symtable);
        if (error != 0) {
            return error;
        }
        error = semantic_analysis(node->if_stmt.else_branch, symtable);
        if (error != 0) {
            return error;
        }
        break;
    case AST_WHILE:
        error = semantic_analysis(node->while_stmt.condition, symtable);
        if (error != 0) {
            return error;
        }
        if (node->while_stmt.condition->type != AST_TYPE_BOOL) {
            return ERROR_TYPE_SEMANTIC;
        }
        error = semantic_analysis(node->while_stmt.body, symtable);
        if (error != 0) {
            return error;
        }
        break;
    case AST_RETURN: {
        // Check if we are inside a function
        SymbolTableEntry* func_return = symtable_lookup(symtable, "%return");
        if (func_return == NULL) {
            return ERROR_INTERNAL;
        }

        AstType expected_return_type = AST_TYPE_UNIT;

        // If the return statement has a value, analyze it and get its type
        if (node->return_stmt.return_value != NULL) {
            error = semantic_analysis(node->return_stmt.return_value, symtable);
            if (error != 0) {
                return error;
            }
            expected_return_type = node->return_stmt.return_value->type;
        }

        if (expected_return_type != func_return->type) {
            return ERROR_TYPE_SEMANTIC;
        }
    } break;
    case AST_INT_LIT:
        node->type = AST_TYPE_INT;
        break;
    case AST_DOUBLE_LIT:
        node->type = AST_TYPE_DOUBLE;
        break;
    case AST_STRING_LIT:
        node->type = AST_TYPE_STRING;
        break;
    case AST_UNIT_LIT:
        node->type = AST_TYPE_UNIT;
        break;
    case AST_VAR: {
        // Read variable type
        SymbolTableEntry* var = symtable_lookup(symtable, node->var.name);
        if (var == NULL) {
            return ERROR_UNDEFINED_SEMANTIC;
        }
        var->is_used = true;
        node->type = var->type;
    } break;
    case AST_UNARY: {

        error = semantic_analysis(node->unary.operand, symtable);
        if (error != 0) {
            return error;
        }
        AstOp unary_op = node->unary.op;
        AstType operand = node->unary.operand->type;
        if (unary_op == AST_OP_NEG) {
            if (operand != AST_TYPE_INT && operand != AST_TYPE_DOUBLE) {
                return ERROR_TYPE_SEMANTIC;
            }
        }

        node->type = operand;
    } break;
    case AST_BINARY: {

        error = semantic_analysis(node->binary.left, symtable);
        if (error != 0) {
            return error;
        }
        error = semantic_analysis(node->binary.right, symtable);
        if (error != 0) {
            return error;
        }

        AstOp binary_op = node->binary.op;
        AstType left = node->binary.left->type;
        AstType right = node->binary.right->type;

        bool both_string = (left == AST_TYPE_STRING && right == AST_TYPE_STRING);
        bool both_int = (left == AST_TYPE_INT && right == AST_TYPE_INT);
        bool both_double = (left == AST_TYPE_DOUBLE && right == AST_TYPE_DOUBLE);
        bool int_double = (left == AST_TYPE_INT && right == AST_TYPE_DOUBLE) || (left == AST_TYPE_DOUBLE && right == AST_TYPE_INT);

        switch (binary_op) {
        case AST_OP_ADD:
            if (both_string) {
                node->type = AST_TYPE_STRING;
            } else if (both_int) {
                node->type = AST_TYPE_INT;
            } else if (int_double || both_double) {
                node->type = AST_TYPE_DOUBLE;
            } else {
                return ERROR_TYPE_SEMANTIC;
            }
            break;
        case AST_OP_SUB:
            if (both_int) {
                node->type = AST_TYPE_INT;
            } else if (int_double || both_double) {
                node->type = AST_TYPE_DOUBLE;
            } else {
                return ERROR_TYPE_SEMANTIC;
            }
            break;
        case AST_OP_MUL:
            if (both_int) {
                node->type = AST_TYPE_INT;
            } else if (int_double || both_double) {
                node->type = AST_TYPE_DOUBLE;
            } else {
                return ERROR_TYPE_SEMANTIC;
            }
            break;
        case AST_OP_DIV:
            if (both_int) {
                node->type = AST_TYPE_INT;
            } else if (int_double || both_double) {
                node->type = AST_TYPE_DOUBLE;
            } else {
                return ERROR_TYPE_SEMANTIC;
            }
            break;
        case AST_OP_LT:
        case AST_OP_LE:
        case AST_OP_GT:
        case AST_OP_GE:
        case AST_OP_EQ:
        case AST_OP_NEQ:
            if (both_string) {
                node->type = AST_TYPE_BOOL;
            } else if (both_int) {
                node->type = AST_TYPE_BOOL;
            } else if (int_double || both_double) {
                node->type = AST_TYPE_BOOL;
            } else {
                return ERROR_TYPE_SEMANTIC;
            }
            break;
        default:
            return ERROR_TYPE_SEMANTIC;
        }
    } break;
    case AST_CALL: {
        SymbolTableEntry* func = symtable_lookup(symtable, node->call.name);
        if (func == NULL) {
            return ERROR_UNDEFINED_SEMANTIC;
        }
        if (func->kind != KIND_FUNCTION) {
            return ERROR_TYPE_SEMANTIC;
        }

        int expected_param_count = func->param_count;
        int actual_param_count = 0;
        AstNode* arg = node->call.first_arg;
        while (arg != NULL) {
            actual_param_count++;
            error = semantic_analysis(arg, symtable);
            if (error != 0) {
                return error;
            }
            arg = arg->next;
        }

        if (expected_param_count != actual_param_count) {
            return ERROR_FUNCTION_SEMANTIC;
        }

        node->type = func->type;
    } break;
    default:
        return ERROR_INTERNAL;
    }
    return error;
}