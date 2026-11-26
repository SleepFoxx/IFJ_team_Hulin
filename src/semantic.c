/*
 * Project: Implementation of a compiler for the IFJ26 language
 * File: semantic.c
 * Description: Semantic analysis implementation file
 * Author: [Martin Synák] (xsynakm00)
 * Date: 08.11.2026
 */

#include <stdlib.h>
#include <string.h>

#include "ast.h"
#include "error.h"
#include "semantic.h"
#include "symtable.h"

typedef struct FuncFrame {
    SymbolTableEntry* entry;
    struct FuncFrame* prev;
} FuncFrame;

static symtable_t* functions = NULL;
static FuncFrame* current_frame = NULL;
static int unique_var_id = 0;

static symtable_t* ext_methods[16] = { NULL };

/**
 *  Analyze a function or extension method definition.
 *
 *  @param node Pointer to the function AST node (AST_FUNC)
 *  @return 0 on success, or a corresponding semantic/internal error code on failure
 */
static int analyze_function(AstNode* node);

/**
 *  Analyze function parameters, body statements, and validate or infer its return type.
 *
 *  @param node Pointer to the function AST node
 *  @param entry Pointer to the function's symbol table entry
 *  @param locals Pointer to the local symbol table for the function
 *  @return 0 on success,
 *          corresponding semantic/internal error code on failure
 */
static int analyze_function_body(AstNode* node, SymbolTableEntry* entry, symtable_t* locals);

/**
 *  Check whether an actual expression type is compatible with an expected type.
 *
 *  @param expected Expected AST data type
 *  @param actual Actual AST data type of the expression
 *  @return true if the actual type can be used where the expected type is required,
 *          false otherwise
 */
static bool is_type_compatible(AstType expected, AstType actual);

/**
 *  Register all built-in functions into global functions scope (no other scope)
 *
 *  @return 0 on success,
 *          error from symtable_insert function
 */
static int builtin_functions(void);

/**
 *  Find and return last statement inside of block
 *
 *  @param block Pointer to block or statement AST node
 *  @return Pointer to last statement
 *          NULL if block is empty
 */
static AstNode* last_statement(AstNode* block);

/**
 *  Determine resulting type of statement
 *
 *  @param statement Pointer to statemnt AST node
 *  @return resulting AST type of the statement,
 *          AST_TYPE_UNIT if it produces no value
 */
static AstType statement_result_type(AstNode* statement);

/**
 *  Check if all branches end with explicit return
 *
 *  @param statement Pointer to statement AST node
 *  @return true if every branch is explicitly
 *          false otherwise
 */
static bool all_branches_return(AstNode* statement);

/**
 *  Determine resulting type of branch based on its last statement
 *
 *  @param branch Pointer to branch AST node
 *  @return AST type of the branch
 *          AST_TYPE_UNIT if it ends with only return
 */
static AstType branch_type(AstNode* branch);

/**
 *  Combine resulting types of branches
 *
 *  @param left AST type of then branch
 *  @param right AST type of else branch
 *  @return combined AST type of branches
 *          AST type unknown if not compatible
 */
static AstType merge_branch_types(AstType left, AstType right);

/**
 *  Count number of nodes
 *
 *  @param first Pointer to first node in linked list
 *  @return Total number of nodes
 */
static int cnt_nodes(const AstNode* first);

/**
 *  Get number of items in specific list at given index
 *
 *  @param list_cnt Total number of lists
 *  @param sizes array of sizes of each lists
 *  @param index index of list
 *  @param total total number of parameters/arguments across all lists
 *  @return Number of items in lists at given index
 */
static int list_size_at_index(int list_cnt, const int* sizes, int index, int total);

/**
 *  Get number of parameters lists for given function
 *
 *  @param func Pointer to function symbol table entry
 *  @return Number of parameters lists (1 for built-in functions)
 */
static int func_list_cnt(const SymbolTableEntry* func);

/**
 *  Get the number of parameters in a specific parameter list of a function
 *
 *  @param func Pointer to function symbol table entry
 *  @param index Index of the parameter list
 *  @return Number of parameters in the specified list
 */
static int func_list_size(const SymbolTableEntry* func, int index);

/**
 *  Check if function has been analyzed before resolving its return type
 *
 *  @param func Pointer to the function's symbol table entry
 *  @return 0 on success,
 *          semantic/internal error code on failure
 */
static int resolve_func(SymbolTableEntry* func);

/**
 *  Analyze call arguments and validate their count, list structure, and types against a function
 *
 *  @param first_arg Pointer to the first argument AST node
 *  @param arg_list_count Number of argument lists
 *  @param arg_list_sizes Array of argument counts per list
 *  @param func Pointer to the called function's symbol table entry
 *  @param symtable Pointer to the current scope's symbol table
 *  @return 0 if all arguments are valid,
 *          corresponding semantic/internal error code on failure
 */
static int check_arguments(AstNode* first_arg, int arg_list_count, const int* arg_list_sizes, SymbolTableEntry* func, symtable_t* symtable);

/**
 *  Free all symbol tables allocated for extension methods
 */
static void free_ext_methods(void);

/**
 *  Resolve the type of a built-in member
 *
 *  @param receiver_type AST data type of the receiver expression
 *  @param name Name of the member
 *  @param is_known_valmem Output flag set to true if the member name matches a built-in property
 *  @return Resulting AST type of the built-in member,
 *          AST_TYPE_UNKNOWN if invalid or unknown
 */
static AstType builtin_member_type(AstType receiver_type, const char* name, bool* is_known_valmem);

static int analyze_program(AstNode* node, symtable_t* symtable);

static int analyze_function(AstNode* node)
{

    // select target method table
    symtable_t* target = node->func.is_extension ? ext_methods[node->func.receiver_type] : functions;

    SymbolTableEntry* entry = (target != NULL) ? symtable_lookup(target, node->func.name) : NULL;
    if (entry == NULL) {
        return ERROR_INTERNAL;
    }
    if (entry->is_analyzed) {
        return 0;
    }

    // create local symbol table
    symtable_t* locals = symtable_init();
    if (locals == NULL) {
        return ERROR_INTERNAL;
    }

    FuncFrame frame = { entry, current_frame };
    current_frame = &frame;
    entry->is_analyzing = true;

    int error = analyze_function_body(node, entry, locals);

    entry->is_analyzing = false;
    entry->is_analyzed = (error == 0);
    current_frame = frame.prev;
    symtable_free(locals);
    return error;
}

static int analyze_function_body(AstNode* node, SymbolTableEntry* entry, symtable_t* locals)
{
    if (!scope_push(locals)) {
        return ERROR_INTERNAL;
    }

    // Helper entry for AST_RETURN
    SymbolTableEntry func_ret_type = { 0 };
    func_ret_type.type = node->func.return_type;
    int error = symtable_insert(locals, "%return", func_ret_type);
    if (error != 0) {
        return error;
    }

    // Insert function parameters into the symbol table
    for (AstNode* param = node->func.first_param; param != NULL; param = param->next) {
        error = semantic_analysis(param, locals);
        if (error != 0) {
            return error;
        }
    }

    if (node->func.block == NULL) {
        return 0;
    }

    // analyze function body statements
    error = semantic_analysis(node->func.block, locals);
    if (error != 0) {
        return error;
    }

    // check last statement and skip if it explicit return or empty
    AstNode* last = last_statement(node->func.block);
    if (last == NULL || last->kind == AST_RETURN) {
        return 0;
    }

    AstType declared = node->func.return_type;
    if (declared == AST_TYPE_UNIT) {
        return 0;
    }
    if (last->kind == AST_IF && all_branches_return(last)) {
        return 0;
    }

    AstType result = statement_result_type(last);
    if (result == AST_TYPE_UNKNOWN) {
        return ERROR_TYPE_SEMANTIC;
    }
    if (declared == AST_TYPE_UNKNOWN) {
        node->func.return_type = result;
        entry->type = result;
    } else if (!is_type_compatible(declared, result)) {
        return ERROR_TYPE_SEMANTIC;
    }
    return 0;
}

static bool is_type_compatible(AstType expected, AstType actual)
{
    if (actual == AST_TYPE_UNKNOWN || actual == AST_TYPE_ANY) {
        return false;
    }
    if (expected == AST_TYPE_ANY) {
        return true;
    }
    // allow return form int to double
    if (expected == AST_TYPE_DOUBLE && actual == AST_TYPE_INT) {
        return true;
    }
    return expected == actual;
}
static int builtin_functions(void)
{
    // parameters definition
    static FuncParam p_any[] = { { "value", AST_TYPE_ANY } };
    static FuncParam p_to_int[] = { { "value", AST_TYPE_DOUBLE } };
    static FuncParam p_str_length[] = { { "value", AST_TYPE_STRING } };
    static FuncParam p_sub_str[] = { { "value", AST_TYPE_STRING }, { "start", AST_TYPE_INT }, { "end", AST_TYPE_INT } };
    static FuncParam p_ord[] = { { "value", AST_TYPE_STRING }, { "index", AST_TYPE_INT } };
    static FuncParam p_chr[] = { { "code", AST_TYPE_INT } };

    static const struct {
        const char* name;
        AstType type;
        int param_count;
        FuncParam* params;
    } builtins[] = {
        { "print", AST_TYPE_UNIT, 1, p_any },
        { "readLine", AST_TYPE_STRING, 0, NULL },
        { "readInt", AST_TYPE_INT, 0, NULL },
        { "readDouble", AST_TYPE_DOUBLE, 0, NULL },
        { "toStr", AST_TYPE_STRING, 1, p_any },
        { "toInt", AST_TYPE_INT, 1, p_to_int },
        { "strLength", AST_TYPE_INT, 1, p_str_length },
        { "subStr", AST_TYPE_STRING, 3, p_sub_str },
        { "ord", AST_TYPE_INT, 2, p_ord },
        { "chr", AST_TYPE_STRING, 1, p_chr },
        { "readBoolean", AST_TYPE_BOOL, 0, NULL },
    };

    // insert functions int symtable
    for (size_t i = 0; i < sizeof(builtins) / sizeof(builtins[0]); i++) {
        SymbolTableEntry entry = { 0 };
        entry.name = (char*)builtins[i].name;
        entry.type = builtins[i].type;
        entry.kind = KIND_FUNCTION;
        entry.mutability = IMMUTABLE;
        entry.is_defined = true;
        entry.is_analyzed = true;
        entry.param_count = builtins[i].param_count;
        entry.params = builtins[i].params;

        int error = symtable_insert(functions, builtins[i].name, entry);
        if (error != 0) {
            return error;
        }
    }
    return 0;
}

static AstNode* last_statement(AstNode* block)
{
    if (block == NULL) {
        return NULL;
    }
    if (block->kind != AST_BLOCK) {
        return block;
    }

    // find last statement
    AstNode* statement = block->block.first_statement;
    while (statement != NULL && statement->next != NULL) {
        statement = statement->next;
    }
    return statement;
}

static AstType statement_result_type(AstNode* statement)
{
    switch (statement->kind) {
    case AST_INT_LIT:
    case AST_DOUBLE_LIT:
    case AST_STRING_LIT:
    case AST_UNIT_LIT:
    case AST_BOOL_LIT:
    case AST_VAR:
    case AST_UNARY:
    case AST_BINARY:
    case AST_CALL:
    case AST_MEMBER:
    case AST_IF:
        return statement->type;
    default:
        return AST_TYPE_UNIT;
    }
}

static bool all_branches_return(AstNode* statement)
{
    if (statement == NULL) {
        return false;
    }
    if (statement->kind == AST_RETURN) {
        return true;
    }
    if (statement->kind == AST_IF) {
        return all_branches_return(last_statement(statement->if_stmt.then_branch))
            && all_branches_return(last_statement(statement->if_stmt.else_branch));
    }
    return false;
}

static AstType branch_type(AstNode* branch)
{
    AstNode* last = last_statement(branch);
    if (last == NULL) {
        return AST_TYPE_UNIT;
    }
    if (last->kind == AST_RETURN) {
        return AST_TYPE_ANY;
    }
    return statement_result_type(last);
}

static AstType merge_branch_types(AstType left, AstType right)
{
    if (left == AST_TYPE_ANY) {
        return right;
    }
    if (right == AST_TYPE_ANY) {
        return left;
    }
    if (left == right) {
        return left;
    }

    // mixed branch returns should return double
    if ((left == AST_TYPE_INT && right == AST_TYPE_DOUBLE) || (left == AST_TYPE_DOUBLE && right == AST_TYPE_INT)) {
        return AST_TYPE_DOUBLE;
    }
    return AST_TYPE_UNKNOWN;
}

static int cnt_nodes(const AstNode* first)
{
    int cnt = 0;
    while (first != NULL) {
        cnt++;
        first = first->next;
    }
    return cnt;
}

static int list_size_at_index(int list_cnt, const int* sizes, int index, int total)
{
    if (sizes != NULL) {
        return sizes[index];
    }
    return (list_cnt == 1 && index == 0) ? total : 0;
}

static int func_list_cnt(const SymbolTableEntry* func)
{
    // built-in functions have no AST node and use single param list
    if (func->ast_node == NULL) {
        return 1;
    }
    return func->ast_node->func.param_list_count;
}

static int func_list_size(const SymbolTableEntry* func, int index)
{
    if (func->ast_node == NULL) {
        return (index == 0) ? func->param_count : 0;
    }
    return list_size_at_index(func->ast_node->func.param_list_count, func->ast_node->func.param_list_sizes, index, func->param_count);
}

static int resolve_func(SymbolTableEntry* func)
{
    // detect recursion
    if (func->is_analyzing) {
        for (FuncFrame* frame = current_frame; frame != NULL; frame = frame->prev) {
            if (frame->entry->type == AST_TYPE_UNKNOWN) {
                return ERROR_TYPE_SEMANTIC;
            }
            if (frame->entry == func) {
                break;
            }
        }
        return 0;
    }
    if (!func->is_analyzed) {
        return analyze_function(func->ast_node);
    }
    return 0;
}

static int check_arguments(AstNode* first_arg, int arg_list_count, const int* arg_list_sizes, SymbolTableEntry* func, symtable_t* symtable)
{
    // analyze argument expressions
    for (AstNode* arg = first_arg; arg != NULL; arg = arg->next) {
        int error = semantic_analysis(arg, symtable);
        if (error != 0) {
            return error;
        }
    }

    // validate number of list and param count in them
    int arg_cnt = cnt_nodes(first_arg);
    int lists = func_list_cnt(func);
    if (arg_list_count != lists || arg_cnt != func->param_count) {
        return ERROR_FUNCTION_SEMANTIC;
    }
    for (int i = 0; i < lists; i++) {
        int arg_size = list_size_at_index(arg_list_count, arg_list_sizes, i, arg_cnt);
        if (arg_size != func_list_size(func, i)) {
            return ERROR_FUNCTION_SEMANTIC;
        }
    }

    // skip  when checking extension method arguments
    bool is_builtin = (func->ast_node == NULL);
    AstNode* param = NULL;
    if (!is_builtin) {
        param = func->ast_node->func.first_param;
        if (func->ast_node->func.is_extension && param != NULL) {
            param = param->next;
        }
    }

    int idx = 0;
    for (AstNode* arg = first_arg; arg != NULL; arg = arg->next) {
        AstType expected = is_builtin ? func->params[idx].type : param->param.param_type;
        if (!is_type_compatible(expected, arg->type)) {
            return ERROR_FUNCTION_SEMANTIC;
        }

        if (!is_builtin) {
            param = param->next;
        }
        idx++;
    }
    return 0;
}

static void free_ext_methods(void)
{
    for (int i = 0; i < 16; i++) {
        if (ext_methods[i] != NULL) {
            symtable_free(ext_methods[i]);
            ext_methods[i] = NULL;
        }
    }
}

static AstType builtin_member_type(AstType receiver_type, const char* name, bool* is_known_valmem)
{

    *is_known_valmem = true;
    if (strcmp(name, "toString") == 0) {
        return AST_TYPE_STRING;
    }
    if (strcmp(name, "toInt") == 0) {
        return (receiver_type == AST_TYPE_DOUBLE || receiver_type == AST_TYPE_INT) ? AST_TYPE_INT : AST_TYPE_UNKNOWN;
    }
    if (strcmp(name, "length") == 0) {
        return (receiver_type == AST_TYPE_STRING) ? AST_TYPE_INT : AST_TYPE_UNKNOWN;
    }
    if (strcmp(name, "floor") == 0) {
        return (receiver_type == AST_TYPE_DOUBLE) ? AST_TYPE_DOUBLE : AST_TYPE_UNKNOWN;
    }
    *is_known_valmem = false;
    return AST_TYPE_UNKNOWN;
}

static int analyze_program(AstNode* node, symtable_t* symtable)
{
    functions = symtable;
    current_frame = NULL;
    unique_var_id = 0;

    int error = builtin_functions();
    if (error != 0) {
        return error;
    }

    AstNode* child = node->program.first_child;

    int main_cnt = 0;
    AstNode* main_func = NULL;

    // First pass: insert function definitions into the symbol table
    while (child != NULL) {
        if (child->kind == AST_FUNC) {

            if (child->func.is_main && !child->func.is_extension) {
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
            func_entry.params = NULL;

            if (child->func.is_extension) {
                AstType rcvr_type = child->func.receiver_type;
                if (rcvr_type <= AST_TYPE_UNKNOWN || rcvr_type >= 16) {
                    return ERROR_TYPE_SEMANTIC;
                }

                if (ext_methods[rcvr_type] == NULL) {
                    ext_methods[rcvr_type] = symtable_init();
                    if (ext_methods[rcvr_type] == NULL) {
                        return ERROR_INTERNAL;
                    }
                }

                func_entry.param_count = cnt_nodes(child->func.first_param) - 1;
                error = symtable_insert(ext_methods[rcvr_type], child->func.name, func_entry);
            } else {
                func_entry.param_count = cnt_nodes(child->func.first_param);
                error = symtable_insert(symtable, child->func.name, func_entry);
            }

            if (error != 0) {
                return error;
            }
        }
        child = child->next;
    }

    if (main_cnt == 0) {
        return ERROR_UNDEFINED_SEMANTIC;
    }
    if (main_cnt > 1) {
        return ERROR_REDEFINITION_SEMANTIC;
    }
    if (main_func->func.first_param != NULL) {
        return ERROR_FUNCTION_SEMANTIC;
    }
    if (main_func->func.return_type != AST_TYPE_UNIT && main_func->func.return_type != AST_TYPE_UNKNOWN) {
        return ERROR_TYPE_SEMANTIC;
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
    if (main_func->func.return_type != AST_TYPE_UNIT) {
        return ERROR_TYPE_SEMANTIC;
    }
    return 0;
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
        free_ext_methods();
        error = analyze_program(node, symtable);
        free_ext_methods();
        return error;
    }
    case AST_BLOCK: {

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
    } break;
    case AST_FUNC:
        return analyze_function(node);
        break;
    case AST_PARAM: {

        SymbolTableEntry param_entry = { 0 };

        param_entry.name = node->param.name;
        param_entry.type = node->param.param_type;
        param_entry.kind = KIND_PARAMETER;
        param_entry.mutability = IMMUTABLE;
        param_entry.is_defined = true;
        param_entry.local_id = ++unique_var_id;
        node->param.local_id = param_entry.local_id;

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
                if (expr_type == AST_TYPE_UNKNOWN || expr_type == AST_TYPE_ANY) {
                    return ERROR_TYPE_SEMANTIC;
                }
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

        variable_def.local_id = ++unique_var_id;
        node->var_def.local_id = variable_def.local_id;
        node->type = variable_def.type;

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

        node->assign.local_id = entry->local_id;

        error = semantic_analysis(node->assign.value, symtable);
        if (error != 0) {
            return error;
        }
        if (!is_type_compatible(entry->type, node->assign.value->type)) {
            return ERROR_TYPE_SEMANTIC;
        }

        node->type = entry->type;
        entry->is_defined = true;
    } break;
    case AST_IF: {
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

        AstType then_type = branch_type(node->if_stmt.then_branch);
        AstType else_type = node->if_stmt.else_branch == NULL ? AST_TYPE_UNIT : branch_type(node->if_stmt.else_branch);

        node->type = merge_branch_types(then_type, else_type);

    } break;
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
        node->type = AST_TYPE_UNIT;
        break;
    case AST_FOR: {
        AstNode* bounds[3] = { node->for_stmt.from, node->for_stmt.to, node->for_stmt.step };
        for (int i = 0; i < 3; i++) {
            if (bounds[i] == NULL) {
                continue;
            }
            error = semantic_analysis(bounds[i], symtable);
            if (error != 0) {
                return error;
            }
            if (bounds[i]->type != AST_TYPE_INT) {
                return ERROR_TYPE_SEMANTIC;
            }
        }

        AstNode* step = node->for_stmt.step;
        if (step != NULL && step->kind == AST_INT_LIT && step->int_lit.value == 0) {
            return ERROR_OTHER_SEMANTIC;
        }

        if (!scope_push(symtable)) {
            return ERROR_INTERNAL;
        }

        SymbolTableEntry loop_var = { 0 };
        loop_var.name = node->for_stmt.loop_var_name;
        loop_var.kind = KIND_VARIABLE;
        loop_var.type = AST_TYPE_INT;
        loop_var.mutability = IMMUTABLE;
        loop_var.is_defined = true;
        loop_var.local_id = ++unique_var_id;

        node->for_stmt.local_id = loop_var.local_id;
        node->for_stmt.limit_id = ++unique_var_id;
        node->for_stmt.step_id = ++unique_var_id;

        error = symtable_insert(symtable, node->for_stmt.loop_var_name, loop_var);
        if (error != 0) {
            return error;
        }

        for (AstNode* cond = node->for_stmt.conditions; cond != NULL; cond = cond->next) {
            error = semantic_analysis(cond, symtable);
            if (error != 0) {
                return error;
            }

            if (cond->type != AST_TYPE_BOOL) {
                return ERROR_TYPE_SEMANTIC;
            }
        }

        error = semantic_analysis(node->for_stmt.body, symtable);
        if (error != 0) {
            return error;
        }

        if (!scope_pop(symtable)) {
            return ERROR_INTERNAL;
        }
        node->type = AST_TYPE_UNIT;

    } break;
    case AST_RETURN: {
        // Check if we are inside a function
        SymbolTableEntry* func_return = symtable_lookup(symtable, "%return");
        if (func_return == NULL) {
            return ERROR_INTERNAL;
        }

        if (func_return->type == AST_TYPE_UNKNOWN) {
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
            if (func_return->type != AST_TYPE_UNIT) {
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
    case AST_BOOL_LIT:
        node->type = AST_TYPE_BOOL;
        break;
    case AST_UNIT_LIT:
        node->type = AST_TYPE_UNIT;
        break;
    case AST_VAR: {
        // Read variable type
        SymbolTableEntry* var = symtable_lookup(symtable, node->var.name);
        if (var == NULL) {
            SymbolTableEntry* func = symtable_lookup(functions, node->var.name);
            if (func == NULL) {
                return ERROR_UNDEFINED_SEMANTIC;
            }

            if (func_list_cnt(func) != 0) {
                return ERROR_FUNCTION_SEMANTIC;
            }

            error = resolve_func(func);
            if (error != 0) {
                return error;
            }

            char* name = node->var.name;
            node->kind = AST_CALL;
            node->call.name = name;
            node->call.first_arg = NULL;
            node->call.arg_list_count = 0;
            node->call.arg_list_sizes = NULL;
            node->type = func->type;
            break;
        }
        if (var->is_defined == false) {
            return ERROR_TYPE_SEMANTIC;
        }

        var->is_used = true;
        node->type = var->type;
        node->var.local_id = var->local_id;
    } break;
    case AST_UNARY: {

        error = semantic_analysis(node->unary.operand, symtable);
        if (error != 0) {
            return error;
        }
        AstOp unary_op = node->unary.op;
        AstType operand = node->unary.operand->type;
        switch (unary_op) {
        case AST_OP_NEG:
            if (operand != AST_TYPE_INT && operand != AST_TYPE_DOUBLE) {
                return ERROR_TYPE_SEMANTIC;
            }
            node->type = operand;
            break;
        case AST_OP_NOT:
            if (operand != AST_TYPE_BOOL) {
                return ERROR_TYPE_SEMANTIC;
            }
            node->type = AST_TYPE_BOOL;
            break;
        default:
            return ERROR_INTERNAL;
            break;
        }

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
        bool both_bool = (left == AST_TYPE_BOOL && right == AST_TYPE_BOOL);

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
        case AST_OP_AND:
        case AST_OP_OR:
            if (both_bool) {
                node->type = AST_TYPE_BOOL;
            } else {
                return ERROR_TYPE_SEMANTIC;
            }
            break;
        case AST_OP_LT:
        case AST_OP_LE:
        case AST_OP_GT:
        case AST_OP_GE:
            if (both_string || both_int || int_double || both_double) {
                node->type = AST_TYPE_BOOL;
            } else {
                return ERROR_TYPE_SEMANTIC;
            }
            break;
        case AST_OP_EQ:
        case AST_OP_NEQ:
            if (both_string || both_int || int_double || both_double || both_unit || both_bool) {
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
        // check if function thats called is in symtable
        SymbolTableEntry* func = symtable_lookup(functions, node->call.name);
        if (func == NULL) {
            return ERROR_UNDEFINED_SEMANTIC;
        }

        error = resolve_func(func);
        if (error != 0) {
            return error;
        }

        // validate function arguments
        error = check_arguments(node->call.first_arg, node->call.arg_list_count, node->call.arg_list_sizes, func, symtable);
        if (error != 0) {
            return error;
        }

        node->type = func->type;
    } break;
    case AST_MEMBER: {
        // analyze reciever expression
        error = semantic_analysis(node->member.receiver, symtable);
        if (error != 0) {
            return error;
        }

        char* name = node->member.member_name;
        AstType receiver_type = node->member.receiver->type;

        if (receiver_type <= AST_TYPE_UNKNOWN || receiver_type >= 16) {
            return ERROR_TYPE_SEMANTIC;
        }

        // resolve built-ins value members
        bool is_valmem = false;
        AstType valmem_type = builtin_member_type(receiver_type, name, &is_valmem);
        bool is_called = (node->member.has_parentheses || node->member.first_arg != NULL);
        if (valmem_type != AST_TYPE_UNKNOWN && !is_called) {
            node->type = valmem_type;
            break;
        }

        symtable_t* methods = ext_methods[receiver_type];
        SymbolTableEntry* method = (methods != NULL) ? symtable_lookup(methods, name) : NULL;
        if (method == NULL) {
            if (valmem_type != AST_TYPE_UNKNOWN) {
                return ERROR_FUNCTION_SEMANTIC;
            }
            return is_valmem ? ERROR_TYPE_SEMANTIC : ERROR_UNDEFINED_SEMANTIC;
        }

        error = resolve_func(method);
        if (error != 0) {
            return error;
        }

        error = check_arguments(node->member.first_arg, node->member.arg_list_count, node->member.arg_list_sizes, method, symtable);
        if (error != 0) {
            return error;
        }
        node->type = method->type;
    } break;
    default:
        return ERROR_INTERNAL;
    }
    return error;
}