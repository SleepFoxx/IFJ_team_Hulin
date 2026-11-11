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


static bool is_type_compatible(AstType expected, AstType actual)
{
    if(expected == AST_TYPE_ANY) {
        return true;
    }
    if (expected == AST_TYPE_DOUBLE && actual == AST_TYPE_INT) {
        return true;
    }
    return expected == actual;
}

static void builtin_functions(symtable_t* symtable){

    SymbolTableEntry entry = { 0 };
    entry.kind = KIND_FUNCTION;
    entry.mutability = IMMUTABLE;
    entry.is_defined = true;


    // print
    entry.name = "print";
    entry.type = AST_TYPE_UNIT;
    entry.param_count = -1;
    symtable_insert(symtable, entry.name, entry);

    // readLine
    entry.name = "readLine";
    entry.type = AST_TYPE_STRING;
    entry.param_count = 0;
    symtable_insert(symtable, entry.name, entry);

    // readInt
    entry.name = "readInt";
    entry.type = AST_TYPE_INT;
    entry.param_count = 0;
    symtable_insert(symtable, entry.name, entry);

    // readDouble
    entry.name = "readDouble";
    entry.type = AST_TYPE_DOUBLE;
    entry.param_count = 0;
    symtable_insert(symtable, entry.name, entry);

    // toString
    entry.name = "toStr";
    entry.type = AST_TYPE_STRING;
    entry.param_count = 1;
    entry.params[0].type = AST_TYPE_ANY;
    symtable_insert(symtable, entry.name, entry);

    // toInt
    entry.name = "toInt";
    entry.type = AST_TYPE_INT;
    entry.param_count = 1;
    entry.params[0].type = AST_TYPE_DOUBLE;
    symtable_insert(symtable, entry.name, entry);

    // strLength
    entry.name = "strLength";
    entry.type = AST_TYPE_INT;
    entry.param_count = 1;
    entry.params[0].type = AST_TYPE_STRING;
    symtable_insert(symtable, entry.name, entry);

    // subString
    entry.name = "subStr";
    entry.type = AST_TYPE_STRING;
    entry.param_count = 3;
    entry.params[0].type = AST_TYPE_STRING;
    entry.params[1].type = AST_TYPE_INT;
    entry.params[2].type = AST_TYPE_INT;
    symtable_insert(symtable, entry.name, entry);

    // ord
    entry.name = "ord";
    entry.type = AST_TYPE_INT;
    entry.param_count = 2;
    entry.params[0].type = AST_TYPE_STRING;
    entry.params[1].type = AST_TYPE_INT;
    symtable_insert(symtable, entry.name, entry);

    // chr
    entry.name = "chr";
    entry.type = AST_TYPE_STRING;
    entry.param_count = 1;
    entry.params[0].type = AST_TYPE_INT;
    symtable_insert(symtable, entry.name, entry);
}

static bool branch_returns(AstNode* node){
    if(node == NULL) {
        return false;
    }

    if(node->kind == AST_RETURN) {
        return true;
    }

    if(node->kind == AST_IF) {
        return branch_returns(node->if_stmt.then_branch) && branch_returns(node->if_stmt.else_branch);
    }
    
    if(node->kind == AST_BLOCK) {
        AstNode* statement = node->block.first_statement;
        while(statement->next != NULL) {
            statement = statement->next;
        }
        return branch_returns(statement);
    }

    return false;
}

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

        builtin_functions(symtable);

        AstNode* child = node->program.first_child;

        int main_cnt = 0;
        AstNode* main_func = NULL;

        // First pass: insert function definitions into the symbol table
        while (child != NULL) {
            if (child->kind == AST_FUNC) {

                if (child->func.is_main) {
                    main_cnt++;
                    main_func = child;
                }


                SymbolTableEntry func_entry = { 0 };
                func_entry.name = child->func.name;
                func_entry.type = child->func.return_type;
                func_entry.kind = KIND_FUNCTION;
                func_entry.mutability = IMMUTABLE;
                func_entry.is_defined = true;
                func_entry.is_analyzed = false;
                func_entry.is_analyzing = false;
                func_entry.ast_node = child;

                AstNode* param_cnt = child->func.first_param;
                int acc = 0;
                while (param_cnt != NULL) {
                    acc++;
                    param_cnt = param_cnt->next;
                }
                func_entry.param_count = acc;
                func_entry.params = (FuncParam*)malloc(sizeof(FuncParam) * acc);

                error = symtable_insert(symtable, child->func.name, func_entry);
                if (error != 0) {
                    return error;
                }
            }
            child = child->next;
        }


        if(main_cnt == 0) {
            return ERROR_UNDEFINED_SEMANTIC;
        } 
        if(main_cnt > 1) {
            return ERROR_REDEFINITION_SEMANTIC;
        }
        if(main_func->func.first_param != NULL) {
            return ERROR_FUNCTION_SEMANTIC;
        }
        if(main_func->func.return_type != AST_TYPE_UNIT) {
            return ERROR_TYPE_SEMANTIC;
        }

        // Second pass: do semantic analysis on everything
        child = node->program.first_child;
        while (child != NULL) {
            if (child->kind == AST_FUNC) {
                SymbolTableEntry* fn = symtable_lookup(symtable, child->func.name);
                if (fn != NULL && fn->is_analyzed) {
                    child = child->next;
                    continue;
                }
            }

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
        if (!scope_pop(symtable)) {
            return ERROR_INTERNAL;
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

            AstNode* last_statement = node->func.block->block.first_statement;
            while (last_statement->next != NULL) {
                last_statement = last_statement->next;
            }

            if (last_statement != NULL && last_statement->kind == AST_IF) {
                bool is_unit = (node->func.return_type == AST_TYPE_UNIT);
                bool is_unknown = (node->func.return_type == AST_TYPE_UNKNOWN);
                bool returns = branch_returns(last_statement);

                if (!is_unit && !returns && !is_unknown) {
                    return ERROR_TYPE_SEMANTIC;
                }
            }

            if(node->func.return_type != AST_TYPE_UNIT && last_statement != NULL) {
                AstType last_type = AST_TYPE_UNIT;

                switch (last_statement->kind) {
                    case AST_INT_LIT:
                        last_type = AST_TYPE_INT;
                        break;
                    case AST_DOUBLE_LIT:
                        last_type = AST_TYPE_DOUBLE;
                        break;
                    case AST_STRING_LIT:
                        last_type = AST_TYPE_STRING;
                        break;
                    case AST_UNIT_LIT:
                        last_type = AST_TYPE_UNIT;
                        break;
                    case AST_VAR:
                    case AST_UNARY:
                    case AST_BINARY:
                    case AST_CALL:
                        last_type = last_statement->type;
                        break;
                    default:
                        break;

                }

                if(node->func.return_type == AST_TYPE_UNKNOWN){
                    node->func.return_type = last_type;

                    SymbolTableEntry* global_func = symtable_lookup(symtable, node->func.name);
                    if (global_func != NULL) {
                        global_func->type = last_type;
                    }
                }else if(node->func.return_type != AST_TYPE_UNIT){
                    if(!is_type_compatible(node->func.return_type, last_type) && (last_statement == NULL || last_statement->kind != AST_RETURN)){
                        return ERROR_TYPE_SEMANTIC;
                    }
                }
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
        variable_def.mutability = node->var_def.is_mutable ? MUTABLE : IMMUTABLE;

        // If there is an initial value analyze it
        if (node->var_def.initial_value != NULL) {
            error = semantic_analysis(node->var_def.initial_value, symtable);
            if (error != 0) {
                return error;
            }

            AstType expr_type = node->var_def.initial_value->type;

            // If the variable has a declared type, check if it matches the initial value's type
            if (node->var_def.declared_type != AST_TYPE_UNKNOWN) {
                if (!is_type_compatible(node->var_def.declared_type, expr_type)) {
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
        if (!is_type_compatible(entry->type, node->assign.value->type)) {
            return ERROR_TYPE_SEMANTIC;
        }

        entry->is_defined = true;
    } break;
    case AST_IF:
        error = semantic_analysis(node->if_stmt.condition, symtable);
        if (error != 0) {
            return error;
        }
        if (!is_type_compatible(AST_TYPE_BOOL, node->if_stmt.condition->type)) {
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
        if (!is_type_compatible(AST_TYPE_BOOL, node->while_stmt.condition->type)) {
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

        if(func_return->type == AST_TYPE_UNKNOWN){
            return ERROR_TYPE_SEMANTIC;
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

        if (!is_type_compatible(func_return->type, expected_return_type)) {
            if(func_return->type != AST_TYPE_UNIT){
                return ERROR_TYPE_SEMANTIC;
            }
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
        if(var->is_defined == false) {
            return ERROR_TYPE_SEMANTIC;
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
        bool both_unit = (left == AST_TYPE_UNIT && right == AST_TYPE_UNIT);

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
        case AST_OP_MUL:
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
            if(both_string || both_int || int_double || both_double || both_unit) {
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

        if(!func->is_analyzed){
            if(func->is_analyzing){
                if(func->type == AST_TYPE_UNKNOWN){
                    return ERROR_TYPE_SEMANTIC;
                }
            }else{
                func->is_analyzing = true;
                error = semantic_analysis(func->ast_node, symtable);
                if (error != 0) {
                    return error;
                }

                func->is_analyzed = true;
                func->is_analyzing = false;

            }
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
            if(expected_param_count != -1 ){
                if(actual_param_count > expected_param_count ) {
                    return ERROR_FUNCTION_SEMANTIC;
                }
                if(!is_type_compatible(func->params[actual_param_count - 1].type, arg->type)) {
                    return ERROR_FUNCTION_SEMANTIC;
                }
            }
            arg = arg->next;
        }

        if (expected_param_count != -1 && expected_param_count != actual_param_count) {
            return ERROR_FUNCTION_SEMANTIC;
        }

        node->type = func->type;
    } break;
    default:
        return ERROR_INTERNAL;
    }
    return error;
}